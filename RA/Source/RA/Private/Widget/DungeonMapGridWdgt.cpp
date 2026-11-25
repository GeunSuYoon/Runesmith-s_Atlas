#include "Widget/DungeonMapGridWdgt.h"

#include "Brushes/SlateColorBrush.h"
#include "Subsystem/DungeonSubsys.h"

UDungeonMapGridWdgt::UDungeonMapGridWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	WhiteBrush = FSlateColorBrush(FLinearColor::White);

	CellColors.Add(EDungeonCellRole::Entrance, FLinearColor(0.25f, 0.6f, 0.3f));
	CellColors.Add(EDungeonCellRole::Corridor, FLinearColor(0.5f, 0.47f, 0.43f));
	CellColors.Add(EDungeonCellRole::Chamber, FLinearColor(0.65f, 0.52f, 0.3f));
	CellColors.Add(EDungeonCellRole::Required, FLinearColor(0.3f, 0.45f, 0.8f));
	CellColors.Add(EDungeonCellRole::Exit, FLinearColor(0.55f, 0.3f, 0.75f));
}

void UDungeonMapGridWdgt::SetViewedFloor(int32 FloorIndex)
{
	// TODO(T006)
}

int32 UDungeonMapGridWdgt::ResolveViewedFloor(const UDungeonSubsys& DungeonSubsys) const
{
	// TODO(T006)
	return 0;
}

const FSlateBrush* UDungeonMapGridWdgt::GetMarkIconBrush(const UDungeonSubsys& DungeonSubsys, FName MarkRowName) const
{
	// TODO(T006): 기존 UDungeonMapWdgt::GetMarkIconBrush(f990fa9)를 옮긴다.
	return nullptr;
}

int32 UDungeonMapGridWdgt::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// TODO(T006): 지형 그리기
	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
