#include "Widget/DamageNumberWdgt.h"

#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UDamageNumberWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetAlignmentInViewport(FVector2D(0.5f, 1.f));
}

void UDamageNumberWdgt::Setup(const FVector& InWorldLocation, float Damage, int32 InStackIndex)
{
	StackIndex = FMath::Max(0, InStackIndex);
	WorldLocation = InWorldLocation;
	OffsetX = FMath::FRandRange(-RandomOffsetX, RandomOffsetX);
	Age = 0.f;
	if (DamageText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Damage"), FText::AsNumber(FMath::CeilToInt(Damage)));
		DamageText->SetText(FText::Format(DamageFormat, Args));
	}
	SetRenderOpacity(1.f);
	UpdatePosition();
}

void UDamageNumberWdgt::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Age += InDeltaTime;
	if (Age >= Lifetime)
	{
		RemoveFromParent();
		return;
	}
	const float FadeStart = Lifetime * (1.f - FadeRatio);
	SetRenderOpacity(Age <= FadeStart ? 1.f : FMath::Clamp(1.f - (Age - FadeStart) / FMath::Max(Lifetime - FadeStart, KINDA_SMALL_NUMBER), 0.f, 1.f));
	UpdatePosition();
}

void UDamageNumberWdgt::UpdatePosition()
{
	APlayerController* PC = GetOwningPlayer();
	FVector2D ScreenPos;
	if (!PC || !PC->ProjectWorldLocationToScreen(WorldLocation, ScreenPos, true))
	{
		SetRenderOpacity(0.f);
		return;
	}
	ScreenPos.X += OffsetX;
	ScreenPos.Y -= RiseSpeed * Age;
	ScreenPos.Y -= StackSpacing * StackIndex;
	SetPositionInViewport(ScreenPos, false);
}
