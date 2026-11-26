#include "Widget/DungeonMapGridWdgt.h"

#include "Brushes/SlateColorBrush.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Subsystem/DungeonSubsys.h"

namespace DungeonMapDraw
{
	const EDungeonDir AllDirs[] = { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West };

	/** 격자 방향의 화면 방향. 북(+X) = 화면 위(-Y), 동(+Y) = 화면 오른쪽(+X) */
	FVector2f ScreenDir(EDungeonDir Dir)
	{
		const FIntPoint Offset = FDungeonLayout::DirOffset(Dir);
		return FVector2f((float)Offset.Y, -(float)Offset.X);
	}

	void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FSlateBrush* Brush,
		const FVector2f& Center, const FVector2f& Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(Out, Layer,
			Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)),
			Brush, ESlateDrawEffect::None, Color);
	}

	FVector2f MeasureText(const FString& Text, const FSlateFontInfo& Font)
	{
		if (!FSlateApplication::IsInitialized())
		{
			return FVector2f::ZeroVector;
		}
		const FVector2D Size(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));
		return FVector2f((float)Size.X, (float)Size.Y);
	}

	/** TopLeft 기준으로 글자를 그린다. */
	void Text(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FString& Text,
		const FSlateFontInfo& Font, const FVector2f& TopLeft, const FLinearColor& Color)
	{
		const FVector2f Size = MeasureText(Text, Font);
		FSlateDrawElement::MakeText(Out, Layer,
			Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft)),
			Text, Font, ESlateDrawEffect::None, Color);
	}

	/** 가운데 정렬 */
	void TextCentered(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FString& InText,
		const FSlateFontInfo& Font, const FVector2f& Center, const FLinearColor& Color)
	{
		const FVector2f Size = MeasureText(InText, Font);
		Text(Out, Layer, Geometry, InText, Font, Center - Size * 0.5f, Color);
	}
}

UDungeonMapGridWdgt::UDungeonMapGridWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 캐시된 위젯 트리에서도 플레이어 위치를 매 프레임 그린다.
	ForceVolatile(true);
	WhiteBrush = FSlateColorBrush(FLinearColor::White);

	CellColors.Add(EDungeonCellRole::Entrance, FLinearColor(0.25f, 0.6f, 0.3f));
	CellColors.Add(EDungeonCellRole::Corridor, FLinearColor(0.5f, 0.47f, 0.43f));
	CellColors.Add(EDungeonCellRole::Chamber, FLinearColor(0.65f, 0.52f, 0.3f));
	CellColors.Add(EDungeonCellRole::Required, FLinearColor(0.3f, 0.45f, 0.8f));
	CellColors.Add(EDungeonCellRole::Exit, FLinearColor(0.55f, 0.3f, 0.75f));
}

void UDungeonMapGridWdgt::SetViewedFloor(int32 FloorIndex)
{
	ViewedFloor = FloorIndex;
}

int32 UDungeonMapGridWdgt::ResolveViewedFloor(const UDungeonSubsys& DungeonSubsys) const
{
	if (!DungeonSubsys.HasDungeon())
	{
		return 0;
	}
	return ViewedFloor == INDEX_NONE ? DungeonSubsys.GetCurrentFloor() : FMath::Clamp(ViewedFloor, 0, DungeonSubsys.GetNumFloors() - 1);
}

const FSlateBrush* UDungeonMapGridWdgt::GetMarkIconBrush(const UDungeonSubsys& DungeonSubsys, FName MarkRowName) const
{
	if (const TSharedPtr<FSlateBrush>* Found = MarkIconBrushes.Find(MarkRowName))
	{
		return Found->Get();
	}

	TSharedPtr<FSlateBrush> Brush;
	const FDungeonMarkRow* Row = DungeonSubsys.FindMarkRow(MarkRowName);
	if (Row && !Row->MapIcon.IsNull())
	{
		if (UTexture2D* Icon = Row->MapIcon.LoadSynchronous())
		{
			LoadedIcons.Add(Icon);
			Brush = MakeShared<FSlateBrush>();
			Brush->SetResourceObject(Icon);
			Brush->ImageSize = FVector2D(Icon->GetSizeX(), Icon->GetSizeY());
		}
	}
	MarkIconBrushes.Add(MarkRowName, Brush);
	return Brush.Get();
}

int32 UDungeonMapGridWdgt::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace DungeonMapDraw;

	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const UWorld* World = GetWorld();
	const UDungeonSubsys* DungeonSubsys = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		return LayerId;
	}

	const int32 ViewFloor = ResolveViewedFloor(*DungeonSubsys);
	const FDungeonLayout* ViewLayout = DungeonSubsys->FindFloorLayout(ViewFloor);
	const FDungeonFloorRecord* ViewRecord = DungeonSubsys->FindFloorRecord(ViewFloor);
	if (!ViewLayout || !ViewRecord)
	{
		return LayerId;
	}

	const FVector2f WidgetSize(AllottedGeometry.GetLocalSize());
	const FVector2f MapMin(GridPadding.Left, GridPadding.Top);
	const FVector2f MapArea(WidgetSize.X - GridPadding.GetTotalSpaceAlong<Orient_Horizontal>(),
		WidgetSize.Y - GridPadding.GetTotalSpaceAlong<Orient_Vertical>());
	if (MapArea.X <= 0.f || MapArea.Y <= 0.f)
	{
		return LayerId;
	}

	const FDungeonLayout& Layout = *ViewLayout;
	const FDungeonFloorRecord& Record = *ViewRecord;
	const bool bViewingCurrentFloor = ViewFloor == DungeonSubsys->GetCurrentFloor();
	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", LabelFontSize);
	const int32 PassageLayer = LayerId + 1;
	const int32 CellLayer = LayerId + 2;
	const int32 MarkLayer = LayerId + 3;
	const int32 TopLayer = MarkLayer + 3;

	// 격자 배치: 북이 위. 화면 열 = Y, 화면 행 = (GridSize.X - 1 - X)
	const float Pitch = FMath::Min(MapArea.X / Layout.GridSize.Y, MapArea.Y / Layout.GridSize.X);
	const FVector2f GridPixelSize(Pitch * Layout.GridSize.Y, Pitch * Layout.GridSize.X);
	const FVector2f GridTopLeft = MapMin + (MapArea - GridPixelSize) * 0.5f;

	auto GridToScreen = [&Layout, Pitch, GridTopLeft](const FVector2D& GridPos)
	{
		return GridTopLeft + FVector2f(((float)GridPos.Y + 0.5f) * Pitch, ((float)(Layout.GridSize.X - 1) - (float)GridPos.X + 0.5f) * Pitch);
	};
	auto CellCenter = [&GridToScreen](const FIntPoint& Coord)
	{
		return GridToScreen(FVector2D(Coord.X, Coord.Y));
	};

	const float CellSizePx = Pitch * CellFillRatio;
	const float PassagePx = Pitch * PassageWidthRatio;

	// 현재 칸 강조와 플레이어 점은 지금 있는 층을 볼 때만
	FIntPoint PlayerCell;
	const bool bHasPlayerCell = bViewingCurrentFloor && DungeonSubsys->GetPlayerCell(PlayerCell);

	for (const FDungeonCell& MapCell : Layout.Cells)
	{
		const FIntPoint& Coord = MapCell.Coord;
		const bool bVisited = Record.IsVisited(Coord);
		if (!bVisited && !Record.IsRevealed(Coord))
		{
			continue;
		}
		const FVector2f Center = CellCenter(Coord);

		// 통로와 금 간 벽
		for (const EDungeonDir Dir : AllDirs)
		{
			const EDungeonEdge Edge = MapCell.GetEdge(Dir);
			const FIntPoint NextCoord = Coord + FDungeonLayout::DirOffset(Dir);
			const bool bNextVisible = Record.IsVisited(NextCoord) || Record.IsRevealed(NextCoord);
			if (!bVisited && !bNextVisible)
			{
				continue;
			}
			// 양쪽이 보이면 경계 하나를 한 번만 그린다.
			if (bNextVisible && (Dir == EDungeonDir::South || Dir == EDungeonDir::West))
			{
				continue;
			}

			const FVector2f ScreenDirection = ScreenDir(Dir);
			const bool bHorizontal = FMath::Abs(ScreenDirection.X) > 0.f;
			if (Edge == EDungeonEdge::Passage)
			{
				// 보이는 이웃끼리는 중심을 잇고, 방문 칸에서 미탐지 칸으로는 출구만 그린다.
				const float Length = bNextVisible ? Pitch : Pitch * 0.5f;
				const FVector2f Mid = Center + ScreenDirection * (Length * 0.5f);
				const FVector2f Size = bHorizontal ? FVector2f(Length, PassagePx) : FVector2f(PassagePx, Length);
				Box(OutDrawElements, PassageLayer, AllottedGeometry, &WhiteBrush, Mid, Size, PassageColor);
			}
			else if (Edge == EDungeonEdge::CrackedWall)
			{
				const FVector2f Mid = Center + ScreenDirection * (Pitch * 0.5f);
				const float Length = Pitch * CrackedWallLengthRatio;
				const float Thickness = PassagePx * 0.6f;
				const FVector2f Size = bHorizontal ? FVector2f(Thickness, Length) : FVector2f(Length, Thickness);
				Box(OutDrawElements, MarkLayer, AllottedGeometry, &WhiteBrush, Mid, Size, CrackedWallColor);
			}
		}

		// 칸
		if (bHasPlayerCell && Coord == PlayerCell)
		{
			const float HaloPx = CellSizePx + Pitch * CurrentCellHaloRatio * 2.f;
			Box(OutDrawElements, CellLayer, AllottedGeometry, &WhiteBrush, Center, FVector2f(HaloPx, HaloPx), CurrentCellColor);
		}
		const FLinearColor* RoleColor = CellColors.Find(MapCell.Role);
		FLinearColor Fill = RoleColor ? *RoleColor : DefaultCellColor;
		if (!bVisited)
		{
			Fill.A *= RevealedCellOpacity;
		}
		Box(OutDrawElements, CellLayer + (bHasPlayerCell && Coord == PlayerCell ? 1 : 0), AllottedGeometry, &WhiteBrush,
			Center, FVector2f(CellSizePx, CellSizePx), Fill);
	}

	// 조사한 표식은 이름까지, 미방문 탐지 칸은 기호만 표시한다.
	const float IconPx = Pitch * MarkIconRatio;
	for (const FDungeonCell& MapCell : Layout.Cells)
	{
		const FIntPoint& Coord = MapCell.Coord;
		const bool bSurveyed = Record.IsSurveyed(Coord);
		const bool bPreview = Record.IsRevealed(Coord) && !Record.IsVisited(Coord);
		if (MapCell.MarkRowName.IsNone() || (!bSurveyed && !bPreview))
		{
			continue;
		}

		const float Opacity = bPreview ? RevealedCellOpacity : 1.f;
		const FVector2f Center = CellCenter(Coord) - FVector2f(0.f, Pitch * 0.08f);
		if (const FSlateBrush* IconBrush = GetMarkIconBrush(*DungeonSubsys, MapCell.MarkRowName))
		{
			Box(OutDrawElements, MarkLayer + 1, AllottedGeometry, IconBrush, Center, FVector2f(IconPx, IconPx), FLinearColor::White.CopyWithNewOpacity(Opacity));
		}
		else
		{
			// 아이콘이 없으면 테두리 있는 사각 기호
			Box(OutDrawElements, MarkLayer + 1, AllottedGeometry, &WhiteBrush, Center, FVector2f(IconPx, IconPx), FLinearColor::Black.CopyWithNewOpacity(Opacity));
			Box(OutDrawElements, MarkLayer + 2, AllottedGeometry, &WhiteBrush, Center, FVector2f(IconPx, IconPx) * 0.7f, MarkColor.CopyWithNewOpacity(MarkColor.A * Opacity));
		}

		if (bPreview)
		{
			continue;
		}
		const FDungeonMarkRow* Row = DungeonSubsys->FindMarkRow(MapCell.MarkRowName);
		const FString Name = (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName.ToString() : MapCell.MarkRowName.ToString();
		TextCentered(OutDrawElements, TopLayer, AllottedGeometry, Name, LabelFont, Center + FVector2f(0.f, IconPx * 0.5f + (float)LabelFontSize), LabelColor);
	}

	// 플레이어 위치
	const APawn* Pawn = bViewingCurrentFloor ? GetOwningPlayerPawn() : nullptr;
	if (Pawn)
	{
		FVector2D GridPos;
		if (DungeonSubsys->WorldToGridPosition(Pawn->GetActorLocation(), GridPos))
		{
			Box(OutDrawElements, TopLayer, AllottedGeometry, &WhiteBrush, GridToScreen(GridPos), FVector2f(PlayerDotSize, PlayerDotSize), PlayerColor);
		}
	}

	return TopLayer;
}
