#include "Widget/DungeonMapWdgt.h"

#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/BackpackWdgt.h"
#include "Widget/DungeonMapGridWdgt.h"

void UDungeonMapWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// TODO(T006): HitTestInvisible, UDungeonSubsys 이벤트 구독, 현재 층으로 초기화, RefreshInfo
}

void UDungeonMapWdgt::NativeDestruct()
{
	// TODO(T006): 구독 해제

	Super::NativeDestruct();
}

int32 UDungeonMapWdgt::GetViewedFloor() const
{
	// TODO(T006)
	return 0;
}

void UDungeonMapWdgt::ShiftViewedFloor(int32 Delta)
{
	// TODO(T006)
}

void UDungeonMapWdgt::RefreshInfo()
{
	// TODO(T006)
}

UDungeonSubsys* UDungeonMapWdgt::GetDungeonSubsys() const
{
	// TODO(T006)
	return nullptr;
}

void UDungeonMapWdgt::SetViewedFloorInternal(int32 FloorIndex)
{
	// TODO(T006)
}

void UDungeonMapWdgt::HandleDungeonBuilt()
{
	// TODO(T006)
}

void UDungeonMapWdgt::HandleFloorChanged(int32 FloorIndex)
{
	// TODO(T006)
}

void UDungeonMapWdgt::HandleCellEntered(FIntPoint Coord, bool bFirstVisit)
{
	// TODO(T006)
}

void UDungeonMapWdgt::HandleEdgeChanged(FIntPoint Coord, EDungeonDir Dir, EDungeonEdge NewEdge)
{
	// TODO(T006)
}

void UDungeonMapWdgt::HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName)
{
	// TODO(T006)
}
