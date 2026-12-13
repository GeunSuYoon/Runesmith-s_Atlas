#include "Widget/RadarWdgt.h"

#include "Subsystem/ObjectPoolSubsys.h"
#include "AbilitySystemComponent.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Character/CombatChar.h"
#include "Enemy/EnemyChar.h"
#include "AbilitySystemGlobals.h"
#include "GAS/StatAttrSet.h"
#include "Level/DungeonMarkAct.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GAS/RAGameplayTags.h"
#include "Rendering/DrawElements.h"

namespace RadarDraw
{
	void Circle(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius,
		const FLinearColor& Color, float Thickness)
	{
		constexpr int32 Segments = 48;
		TArray<FVector2f> Points;
		Points.Reserve(Segments + 1);
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Angle = 2.f * PI * Index / Segments;
			Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
	}

	void Dot(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FSlateBrush* Brush, const FVector2f& Center,
		float Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(Center - FVector2f(Size * 0.5f))),
			Brush, ESlateDrawEffect::None, Color);
	}
}

URadarWdgt::URadarWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ForceVolatile(true);
	CircleBrush = FSlateRoundedBoxBrush(FLinearColor::White);
	TrackedTags.AddTag(RATags::Team_Enemy);
	IgnoredTags.AddTag(RATags::State_Dead);
}

void URadarWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

int32 URadarWdgt::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace RadarDraw;

	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FVector2f WidgetSize = FVector2f(AllottedGeometry.GetLocalSize());
	const FVector2f Center = WidgetSize * 0.5f;
	const float Radius = FMath::Max(1.f, FMath::Min(WidgetSize.X, WidgetSize.Y) * 0.5f - ScreenPadding);

	// 배경 원과 링
	Dot(OutDrawElements, ++LayerId, AllottedGeometry, &CircleBrush, Center, Radius * 2.f, BackgroundColor);
	++LayerId;
	Circle(OutDrawElements, LayerId, AllottedGeometry, Center, Radius, RingColor, 1.5f);
	for (int32 Ring = 1; Ring <= RingCount; ++Ring)
	{
		Circle(OutDrawElements, LayerId, AllottedGeometry, Center, Radius * Ring / (RingCount + 1), RingColor, 1.f);
	}

	// 카메라 시야 (위쪽이 카메라 정면)
	if (ViewConeHalfAngle > 0.f)
	{
		const float Rad = FMath::DegreesToRadians(ViewConeHalfAngle);
		const FVector2f Left = Center + FVector2f(-FMath::Sin(Rad), -FMath::Cos(Rad)) * Radius;
		const FVector2f Right = Center + FVector2f(FMath::Sin(Rad), -FMath::Cos(Rad)) * Radius;
		TArray<FVector2f> Cone = { Left, Center, Right };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Cone,
			ESlateDrawEffect::None, ViewConeColor, true, 1.5f);
	}

	const APlayerController* PC = GetOwningPlayer();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!PC || !Pawn || !World)
	{
		return LayerId;
	}

	const FVector Origin = Pawn->GetActorLocation();
	const float CameraYaw = PC->GetControlRotation().Yaw;
	const FVector Forward = FRotator(0.f, CameraYaw, 0.f).Vector();
	const FVector RightAxis = FVector(-Forward.Y, Forward.X, 0.f);
	const float Scale = Radius / RadarRange;

	// 대상 점
	++LayerId;
	for (TActorIterator<ACombatChar> It(World); It; ++It)
	{
		const ACombatChar* Target = *It;
		if (!Target || Target == Pawn || UObjectPoolSubsys::IsPooledActor(Target))
		{
			continue;
		}
		const UAbilitySystemComponent* ASC = Target->GetAbilitySystemComponent();
		if (!ASC || !ASC->HasAnyMatchingGameplayTags(TrackedTags) || ASC->HasAnyMatchingGameplayTags(IgnoredTags))
		{
			continue;
		}

		const FVector Delta = Target->GetActorLocation() - Origin;
		FVector2f Offset((float)FVector::DotProduct(Delta, RightAxis), -(float)FVector::DotProduct(Delta, Forward));
		Offset *= Scale;
		float Opacity = 1.f;
		if (Offset.Size() > Radius)
		{
			if (!bShowOutOfRangeAtEdge)
			{
				continue;
			}
			Offset = Offset.GetSafeNormal() * Radius;
			Opacity = OutOfRangeOpacity;
		}

		const AEnemyChar* Enemy = Cast<AEnemyChar>(Target);
		const bool bBoss = Enemy && Enemy->IsBoss();
		FLinearColor Color = bBoss ? BossColor : EnemyColor;
		Color.A *= Opacity;
		Dot(OutDrawElements, LayerId, AllottedGeometry, &CircleBrush, Center + Offset, bBoss ? BossDotSize : EnemyDotSize, Color);
	}

	// 탐지 반경 안의 미조사 표식 (마름모)
	if (bShowMarks)
	{
		const UAbilitySystemComponent* PawnASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
		bool bFound = false;
		const float DetectRadius = PawnASC ? PawnASC->GetGameplayAttributeValue(UStatAttrSet::GetMarkDetectRadiusAttribute(), bFound) : 0.f;
		if (bFound && DetectRadius > 0.f)
		{
			for (TActorIterator<ADungeonMarkAct> It(World); It; ++It)
			{
				const ADungeonMarkAct* Mark = *It;
				if (!Mark || Mark->IsSurveyed() || UObjectPoolSubsys::IsPooledActor(Mark))
				{
					continue;
				}
				const FVector Delta = Mark->GetActorLocation() - Origin;
				if (Delta.Size2D() > DetectRadius)
				{
					continue;
				}
				FVector2f Offset((float)FVector::DotProduct(Delta, RightAxis), -(float)FVector::DotProduct(Delta, Forward));
				Offset *= Scale;
				if (Offset.Size() > Radius)
				{
					Offset = Offset.GetSafeNormal() * Radius;
				}
				const FVector2f P = Center + Offset;
				const float Half = MarkSize * 0.5f;
				TArray<FVector2f> Diamond = { P + FVector2f(0.f, -Half), P + FVector2f(Half, 0.f), P + FVector2f(0.f, Half), P + FVector2f(-Half, 0.f), P + FVector2f(0.f, -Half) };
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Diamond,
					ESlateDrawEffect::None, MarkColor, true, 2.5f);
			}
		}
	}

	// 플레이어 화살표: 캐릭터가 향한 방향을 카메라 기준으로 돌린다
	++LayerId;
	const float RelativeYaw = FMath::DegreesToRadians(Pawn->GetActorRotation().Yaw - CameraYaw);
	const FVector2f Dir(FMath::Sin(RelativeYaw), -FMath::Cos(RelativeYaw));
	const FVector2f Side(-Dir.Y, Dir.X);
	const FVector2f Tip = Center + Dir * (PlayerArrowSize * 0.6f);
	const FVector2f Back = Center - Dir * (PlayerArrowSize * 0.4f);
	TArray<FVector2f> Arrow = { Tip, Back + Side * (PlayerArrowSize * 0.4f), Center - Dir * (PlayerArrowSize * 0.15f),
		Back - Side * (PlayerArrowSize * 0.4f), Tip };
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Arrow,
		ESlateDrawEffect::None, PlayerColor, true, 2.5f);
	return LayerId;
}
