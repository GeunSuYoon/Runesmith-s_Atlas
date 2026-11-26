#include "Widget/DungeonMapWdgt.h"

#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Widget/DungeonMapGridWdgt.h"
#include "Widget/DungeonMapInfoWdgt.h"

void UDungeonMapWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// 자신은 클릭을 막지 않고 자식(배낭 칸·버튼, M2-5)은 클릭을 받는다.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UDungeonSubsys* DungeonSubsys = GetDungeonSubsys())
	{
		DungeonSubsys->OnDungeonBuilt.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleDungeonBuilt);
		DungeonSubsys->OnFloorChanged.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleFloorChanged);
		DungeonSubsys->OnCellEntered.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleCellEntered);
		DungeonSubsys->OnEdgeChanged.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleEdgeChanged);
		DungeonSubsys->OnMarkSurveyed.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleMarkSurveyed);
		DungeonSubsys->OnCellsRevealed.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleCellsRevealed);
	}
	SetViewedFloorInternal(INDEX_NONE);
	RefreshInfo();
}

void UDungeonMapWdgt::NativeDestruct()
{
	if (UDungeonSubsys* DungeonSubsys = GetDungeonSubsys())
	{
		DungeonSubsys->OnDungeonBuilt.RemoveDynamic(this, &UDungeonMapWdgt::HandleDungeonBuilt);
		DungeonSubsys->OnFloorChanged.RemoveDynamic(this, &UDungeonMapWdgt::HandleFloorChanged);
		DungeonSubsys->OnCellEntered.RemoveDynamic(this, &UDungeonMapWdgt::HandleCellEntered);
		DungeonSubsys->OnEdgeChanged.RemoveDynamic(this, &UDungeonMapWdgt::HandleEdgeChanged);
		DungeonSubsys->OnMarkSurveyed.RemoveDynamic(this, &UDungeonMapWdgt::HandleMarkSurveyed);
		DungeonSubsys->OnCellsRevealed.RemoveDynamic(this, &UDungeonMapWdgt::HandleCellsRevealed);
	}
	Super::NativeDestruct();
}

int32 UDungeonMapWdgt::GetViewedFloor() const
{
	const UDungeonSubsys* DungeonSubsys = GetDungeonSubsys();
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		return 0;
	}
	return ViewedFloor == INDEX_NONE ? DungeonSubsys->GetCurrentFloor() : FMath::Clamp(ViewedFloor, 0, DungeonSubsys->GetNumFloors() - 1);
}

void UDungeonMapWdgt::ShiftViewedFloor(int32 Delta)
{
	const UDungeonSubsys* DungeonSubsys = GetDungeonSubsys();
	if (DungeonSubsys && DungeonSubsys->HasDungeon())
	{
		const int64 RequestedFloor = static_cast<int64>(GetViewedFloor()) + Delta;
		const int32 NewFloor = static_cast<int32>(FMath::Clamp<int64>(RequestedFloor, 0, DungeonSubsys->GetNumFloors() - 1));
		SetViewedFloorInternal(NewFloor);
		RefreshInfo();
	}
}

void UDungeonMapWdgt::RefreshInfo()
{
	const UDungeonSubsys* DungeonSubsys = GetDungeonSubsys();
	const bool bHasDungeon = DungeonSubsys && DungeonSubsys->HasDungeon();
	const int32 Floor = GetViewedFloor();

	MapInfo->Refresh(Floor);

	const bool bHasFloorRecord = bHasDungeon && DungeonSubsys->FindFloorLayout(Floor) && DungeonSubsys->FindFloorRecord(Floor);
	SetShown(FloorHintText, bHasDungeon && DungeonSubsys->GetNumFloors() > 1);
	SetShown(NoDungeonNotice, !bHasDungeon);
	SetShown(UnvisitedFloorNotice, bHasDungeon && !bHasFloorRecord);
}

void UDungeonMapWdgt::SetShown(UWidget* Target, bool bShown)
{
	if (Target)
	{
		Target->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

UDungeonSubsys* UDungeonMapWdgt::GetDungeonSubsys() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
}

void UDungeonMapWdgt::SetViewedFloorInternal(int32 FloorIndex)
{
	ViewedFloor = FloorIndex;
	MapGrid->SetViewedFloor(FloorIndex);
}

void UDungeonMapWdgt::HandleDungeonBuilt()
{
	SetViewedFloorInternal(INDEX_NONE);
	RefreshInfo();
}

void UDungeonMapWdgt::HandleFloorChanged(int32 FloorIndex)
{
	SetViewedFloorInternal(INDEX_NONE);
	RefreshInfo();
}

void UDungeonMapWdgt::HandleCellEntered(FIntPoint Coord, bool bFirstVisit)
{
	RefreshInfo();
}

void UDungeonMapWdgt::HandleEdgeChanged(FIntPoint Coord, EDungeonDir Dir, EDungeonEdge NewEdge)
{
	RefreshInfo();
}

void UDungeonMapWdgt::HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName)
{
	RefreshInfo();
}

void UDungeonMapWdgt::HandleCellsRevealed()
{
	RefreshInfo();
}
