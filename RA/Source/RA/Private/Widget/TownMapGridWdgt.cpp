#include "Widget/TownMapGridWdgt.h"

#include "Brushes/SlateColorBrush.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Level/TownFacilityAct.h"
#include "Level/TrainingZoneVol.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace TownMapDraw
{
	void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FSlateBrush* Brush,
		const FVector2f& TopLeft, const FVector2f& Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft)),
			Brush, ESlateDrawEffect::None, Color);
	}

	void TextCentered(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FString& Text,
		const FSlateFontInfo& Font, const FVector2f& Center, const FLinearColor& Color)
	{
		if (Text.IsEmpty() || !FSlateApplication::IsInitialized())
		{
			return;
		}
		const FVector2D Measured = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
		const FVector2f Size((float)Measured.X, (float)Measured.Y);
		FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)),
			Text, Font, ESlateDrawEffect::None, Color);
	}
}

UTownMapGridWdgt::UTownMapGridWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ForceVolatile(true);
	WhiteBrush = FSlateColorBrush(FLinearColor::White);
}

int32 UTownMapGridWdgt::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace TownMapDraw;

	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FVector2f WidgetSize = FVector2f(AllottedGeometry.GetLocalSize());
	Box(OutDrawElements, ++LayerId, AllottedGeometry, &WhiteBrush, FVector2f::ZeroVector, WidgetSize, BackgroundColor);

	UWorld* World = GetWorld();
	if (!World)
	{
		return LayerId;
	}

	struct FFacilityMark { FVector Location; FString Name; };
	TArray<FFacilityMark> Facilities;
	TArray<FBox> Zones;
	FBox Bounds(ForceInit);

	for (TActorIterator<ATownFacilityAct> It(World); It; ++It)
	{
		Facilities.Add({ It->GetActorLocation(), It->GetFacilityName().ToString() });
		Bounds += It->GetActorLocation();
	}
	for (TActorIterator<ATrainingZoneVol> It(World); It; ++It)
	{
		const FBox ZoneBounds = It->GetComponentsBoundingBox(true);
		if (ZoneBounds.IsValid)
		{
			Zones.Add(ZoneBounds);
			Bounds += ZoneBounds;
		}
	}
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (Pawn)
	{
		Bounds += Pawn->GetActorLocation();
	}
	if (!Bounds.IsValid)
	{
		return LayerId;
	}
	Bounds = Bounds.ExpandBy(FVector(WorldMargin, WorldMargin, 0.f));

	// 월드 X(북) = 화면 위, 월드 Y(동) = 화면 오른쪽. 비율 유지.
	const float WorldHeight = FMath::Max(1.f, (float)(Bounds.Max.X - Bounds.Min.X));
	const float WorldWidth = FMath::Max(1.f, (float)(Bounds.Max.Y - Bounds.Min.Y));
	const FVector2f Usable = WidgetSize - FVector2f(ScreenPadding * 2.f);
	if (Usable.X <= 0.f || Usable.Y <= 0.f)
	{
		return LayerId;
	}
	const float Scale = FMath::Min(Usable.X / WorldWidth, Usable.Y / WorldHeight);
	const FVector2f Origin = FVector2f(ScreenPadding) + (Usable - FVector2f(WorldWidth, WorldHeight) * Scale) * 0.5f;
	auto ToScreen = [&](const FVector& World) -> FVector2f
	{
		return Origin + FVector2f((float)(World.Y - Bounds.Min.Y), (float)(Bounds.Max.X - World.X)) * Scale;
	};

	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", LabelFontSize);

	++LayerId;
	for (const FBox& Zone : Zones)
	{
		const FVector2f A = ToScreen(FVector(Zone.Max.X, Zone.Min.Y, 0.f));
		const FVector2f B = ToScreen(FVector(Zone.Min.X, Zone.Max.Y, 0.f));
		Box(OutDrawElements, LayerId, AllottedGeometry, &WhiteBrush, A, B - A, ZoneColor);
		TextCentered(OutDrawElements, LayerId + 1, AllottedGeometry, TrainingZoneLabel.ToString(), LabelFont, (A + B) * 0.5f, LabelColor);
	}

	LayerId += 2;
	for (const FFacilityMark& Facility : Facilities)
	{
		const FVector2f Center = ToScreen(Facility.Location);
		Box(OutDrawElements, LayerId, AllottedGeometry, &WhiteBrush, Center - FVector2f(FacilityMarkerSize * 0.5f),
			FVector2f(FacilityMarkerSize), FacilityColor);
		TextCentered(OutDrawElements, LayerId, AllottedGeometry, Facility.Name, LabelFont,
			Center + FVector2f(0.f, FacilityMarkerSize * 0.5f + LabelFontSize), LabelColor);
	}

	if (Pawn)
	{
		++LayerId;
		const FVector2f Center = ToScreen(Pawn->GetActorLocation());
		const FVector Forward = Pawn->GetActorForwardVector();
		const FVector2f Dir = FVector2f((float)Forward.Y, -(float)Forward.X).GetSafeNormal();
		TArray<FVector2f> Line = { Center, Center + Dir * PlayerFacingLength };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Line,
			ESlateDrawEffect::None, PlayerColor, true, 2.f);
		Box(OutDrawElements, LayerId, AllottedGeometry, &WhiteBrush, Center - FVector2f(PlayerMarkerSize * 0.5f),
			FVector2f(PlayerMarkerSize), PlayerColor);
	}
	return LayerId;
}
