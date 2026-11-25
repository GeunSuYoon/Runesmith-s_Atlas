#include "Widget/DungeonMapWdgt.h"

#include "Data/DungeonDefinitionDA.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"

#define LOCTEXT_NAMESPACE "DungeonMapWdgt"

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

UDungeonMapWdgt::UDungeonMapWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	WhiteBrush = FSlateColorBrush(FLinearColor::White);

	CellColors.Add(EDungeonCellRole::Entrance, FLinearColor(0.25f, 0.6f, 0.3f));
	CellColors.Add(EDungeonCellRole::Corridor, FLinearColor(0.5f, 0.47f, 0.43f));
	CellColors.Add(EDungeonCellRole::Chamber, FLinearColor(0.65f, 0.52f, 0.3f));
	CellColors.Add(EDungeonCellRole::Required, FLinearColor(0.3f, 0.45f, 0.8f));
	CellColors.Add(EDungeonCellRole::Exit, FLinearColor(0.55f, 0.3f, 0.75f));

	BackpackPlaceholderText = LOCTEXT("BackpackPlaceholder", "탐사 배낭 · 안전 주머니\n(M2-5에서 추가)");
	NoDungeonText = LOCTEXT("NoDungeon", "이곳에는 기록할 지도가 없다.");
	UnvisitedFloorText = LOCTEXT("UnvisitedFloor", "아직 내려가 보지 않은 층이다.");
	FloorBrowseHintText = LOCTEXT("FloorBrowseHint", "↑ / ↓ · 마우스 휠: 층 넘겨 보기");
	CurrentFloorMarkText = LOCTEXT("CurrentFloorMark", "· 현재 층");
}

void UDungeonMapWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// 지도는 보기만 한다. 마우스 클릭은 게임(공격)으로 그대로 넘긴다.
	SetVisibility(ESlateVisibility::HitTestInvisible);

	// 열 때마다 현재 층부터 본다.
	ViewedFloor = INDEX_NONE;

	// 떠 있는 동안에만 층 이동을 듣는다. (닫히면 NativeDestruct에서 끊는다)
	if (UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr)
	{
		DungeonSubsys->OnFloorChanged.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleFloorChanged);
	}
}

void UDungeonMapWdgt::NativeDestruct()
{
	if (UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr)
	{
		DungeonSubsys->OnFloorChanged.RemoveDynamic(this, &UDungeonMapWdgt::HandleFloorChanged);
	}

	Super::NativeDestruct();
}

void UDungeonMapWdgt::HandleFloorChanged(int32 FloorIndex)
{
	// 현재 층을 따라가는 상태로 되돌린다.
	ViewedFloor = INDEX_NONE;
}

int32 UDungeonMapWdgt::GetViewedFloor() const
{
	const UWorld* World = GetWorld();
	const UDungeonSubsys* DungeonSubsys = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		return 0;
	}
	return ViewedFloor == INDEX_NONE ? DungeonSubsys->GetCurrentFloor() : FMath::Clamp(ViewedFloor, 0, DungeonSubsys->GetNumFloors() - 1);
}

void UDungeonMapWdgt::ShiftViewedFloor(int32 Delta)
{
	const UWorld* World = GetWorld();
	const UDungeonSubsys* DungeonSubsys = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (DungeonSubsys && DungeonSubsys->HasDungeon())
	{
		ViewedFloor = FMath::Clamp(GetViewedFloor() + Delta, 0, DungeonSubsys->GetNumFloors() - 1);
	}
}

const FSlateBrush* UDungeonMapWdgt::GetMarkIconBrush(const UDungeonSubsys& DungeonSubsys, FName MarkRowName) const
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

int32 UDungeonMapWdgt::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace DungeonMapDraw;

	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FVector2f WidgetSize(AllottedGeometry.GetLocalSize());
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", TitleFontSize);
	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", LabelFontSize);

	const int32 BackLayer = LayerId + 1;
	const int32 PassageLayer = LayerId + 2;
	const int32 CellLayer = LayerId + 3;
	const int32 MarkLayer = LayerId + 4;
	const int32 TopLayer = LayerId + 5;

	// 배경
	Box(OutDrawElements, BackLayer, AllottedGeometry, &WhiteBrush, WidgetSize * 0.5f, WidgetSize, BackgroundColor);

	const FVector2f ContentMin((float)ScreenPadding.Left, (float)ScreenPadding.Top);
	const FVector2f ContentMax(WidgetSize.X - (float)ScreenPadding.Right, WidgetSize.Y - (float)ScreenPadding.Bottom);

	// 오른쪽 배낭 자리 (M2-5)
	float MapRight = ContentMax.X;
	if (BackpackPanelWidth > 0.f)
	{
		const FVector2f PanelMin(ContentMax.X - BackpackPanelWidth, ContentMin.Y);
		const FVector2f PanelSize(BackpackPanelWidth, ContentMax.Y - ContentMin.Y);
		Box(OutDrawElements, BackLayer, AllottedGeometry, &WhiteBrush, PanelMin + PanelSize * 0.5f, PanelSize, PanelColor);
		TextCentered(OutDrawElements, TopLayer, AllottedGeometry, BackpackPlaceholderText.ToString(), LabelFont, PanelMin + PanelSize * 0.5f, TextColor);
		MapRight = PanelMin.X - PanelGap;
	}

	const UWorld* World = GetWorld();
	const UDungeonSubsys* DungeonSubsys = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		TextCentered(OutDrawElements, TopLayer, AllottedGeometry, NoDungeonText.ToString(), TitleFont,
			FVector2f((ContentMin.X + MapRight) * 0.5f, (ContentMin.Y + ContentMax.Y) * 0.5f), TextColor);
		return TopLayer;
	}

	const FDungeonMapRecord& MapRecord = DungeonSubsys->GetMapRecord();
	const UDungeonDefinitionDA* Definition = DungeonSubsys->GetDefinition();
	const int32 ViewFloor = GetViewedFloor();
	const bool bViewingCurrentFloor = ViewFloor == DungeonSubsys->GetCurrentFloor();
	const FDungeonLayout* ViewLayout = DungeonSubsys->FindFloorLayout(ViewFloor);
	const FDungeonFloorRecord* ViewRecord = DungeonSubsys->FindFloorRecord(ViewFloor);

	const FDungeonFloorDef* ViewFloorDef = Definition ? Definition->GetFloor(ViewFloor) : nullptr;
	const FText FloorName = (ViewFloorDef && !ViewFloorDef->DisplayName.IsEmpty())
		? ViewFloorDef->DisplayName : FText::Format(LOCTEXT("FloorFallback", "{0}층"), FText::AsNumber(ViewFloor + 1));
	const FText DungeonName = (Definition && !Definition->DisplayName.IsEmpty()) ? Definition->DisplayName : FText::FromString(GetNameSafe(Definition));
	const FText Title = FText::Format(LOCTEXT("Title", "{0}  {1} ({2}/{3}) {4}   MapSeed {5}"), DungeonName, FloorName,
		FText::AsNumber(ViewFloor + 1), FText::AsNumber(DungeonSubsys->GetNumFloors()),
		bViewingCurrentFloor ? CurrentFloorMarkText : FText::GetEmpty(),
		FText::AsNumber(MapRecord.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
	Text(OutDrawElements, TopLayer, AllottedGeometry, Title.ToString(), TitleFont, ContentMin, TextColor);

	if (DungeonSubsys->GetNumFloors() > 1)
	{
		const FString Hint = FloorBrowseHintText.ToString();
		const FVector2f HintSize = MeasureText(Hint, LabelFont);
		Text(OutDrawElements, TopLayer, AllottedGeometry, Hint, LabelFont, FVector2f(MapRight - HintSize.X, ContentMin.Y), TextColor);
	}

	if (!ViewLayout || !ViewRecord)
	{
		TextCentered(OutDrawElements, TopLayer, AllottedGeometry, UnvisitedFloorText.ToString(), TitleFont,
			FVector2f((ContentMin.X + MapRight) * 0.5f, (ContentMin.Y + ContentMax.Y) * 0.5f), TextColor);
		return TopLayer;
	}

	const FDungeonLayout& Layout = *ViewLayout;
	const FDungeonFloorRecord& Record = *ViewRecord;

	// 기록 수 (이 층 / 전체 층)
	{
		// 지도 값어치: 귀환 정산과 같은 계산(UExpeditionSubsys::EvaluateMap). 의뢰 완료금은 귀환 때 정해지므로 넣지 않는다.
		const FMapValuation Valuation = UExpeditionSubsys::EvaluateMap(Definition, MapRecord, 0);
		const FText Summary = FText::Format(LOCTEXT("Summary", "이 층: 방문한 칸 {0}  조사한 표식 {1} / {2}     전체: 방문한 칸 {3}  조사한 표식 {4}     지도 값어치 {5}G (칸 {6} + 표식 {7})"),
			FText::AsNumber(Record.VisitedCells.Num()), FText::AsNumber(Record.SurveyedMarks.Num()), FText::AsNumber(Layout.MarkPlacements.Num()),
			FText::AsNumber(MapRecord.GetTotalVisitedCells()), FText::AsNumber(MapRecord.GetTotalSurveyedMarks()),
			FText::AsNumber(Valuation.Total), FText::AsNumber(Valuation.CellGold), FText::AsNumber(Valuation.MarkGold));
		Text(OutDrawElements, TopLayer, AllottedGeometry, Summary.ToString(), LabelFont, ContentMin + FVector2f(0.f, (float)TitleFontSize * 1.6f), TextColor);
	}

	// 격자 배치: 북이 위. 화면 열 = Y, 화면 행 = (GridSize.X - 1 - X)
	const FVector2f MapMin(ContentMin.X, ContentMin.Y + HeaderHeight);
	const FVector2f MapArea(FMath::Max(MapRight - MapMin.X, 1.f), FMath::Max(ContentMax.Y - MapMin.Y, 1.f));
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

	for (const FIntPoint& Coord : Record.VisitedCells)
	{
		const FDungeonCell* Cell = Layout.FindCell(Coord);
		if (!Cell)
		{
			continue;
		}
		const FVector2f Center = CellCenter(Coord);

		// 통로와 금 간 벽
		for (const EDungeonDir Dir : AllDirs)
		{
			const EDungeonEdge Edge = Cell->GetEdge(Dir);
			const FIntPoint NextCoord = Coord + FDungeonLayout::DirOffset(Dir);
			const bool bNextVisited = Record.IsVisited(NextCoord);
			// 둘 다 방문한 경계는 북·동쪽에서 한 번만 그린다.
			if (bNextVisited && (Dir == EDungeonDir::South || Dir == EDungeonDir::West))
			{
				continue;
			}

			const FVector2f ScreenDirection = ScreenDir(Dir);
			const bool bHorizontal = FMath::Abs(ScreenDirection.X) > 0.f;
			if (Edge == EDungeonEdge::Passage)
			{
				// 방문한 이웃이면 중심끼리 잇고, 아니면 경계까지 짧게 뻗어 출구만 보인다.
				const float Length = bNextVisited ? Pitch : Pitch * 0.5f;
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
		const FLinearColor* RoleColor = CellColors.Find(Cell->Role);
		Box(OutDrawElements, CellLayer + (bHasPlayerCell && Coord == PlayerCell ? 1 : 0), AllottedGeometry, &WhiteBrush,
			Center, FVector2f(CellSizePx, CellSizePx), RoleColor ? *RoleColor : DefaultCellColor);
	}

	// 조사한 표식: 기호와 이름
	const float IconPx = Pitch * MarkIconRatio;
	for (const FIntPoint& Coord : Record.SurveyedMarks)
	{
		const FDungeonCell* Cell = Layout.FindCell(Coord);
		if (!Cell || Cell->MarkRowName.IsNone())
		{
			continue;
		}

		const FVector2f Center = CellCenter(Coord) - FVector2f(0.f, Pitch * 0.08f);
		if (const FSlateBrush* IconBrush = GetMarkIconBrush(*DungeonSubsys, Cell->MarkRowName))
		{
			Box(OutDrawElements, MarkLayer + 1, AllottedGeometry, IconBrush, Center, FVector2f(IconPx, IconPx), FLinearColor::White);
		}
		else
		{
			// 아이콘이 없으면 테두리 있는 사각 기호
			Box(OutDrawElements, MarkLayer + 1, AllottedGeometry, &WhiteBrush, Center, FVector2f(IconPx, IconPx), FLinearColor::Black);
			Box(OutDrawElements, MarkLayer + 2, AllottedGeometry, &WhiteBrush, Center, FVector2f(IconPx, IconPx) * 0.7f, MarkColor);
		}

		const FDungeonMarkRow* Row = DungeonSubsys->FindMarkRow(Cell->MarkRowName);
		const FString Name = (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName.ToString() : Cell->MarkRowName.ToString();
		TextCentered(OutDrawElements, TopLayer, AllottedGeometry, Name, LabelFont, Center + FVector2f(0.f, IconPx * 0.5f + (float)LabelFontSize), TextColor);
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

#undef LOCTEXT_NAMESPACE
