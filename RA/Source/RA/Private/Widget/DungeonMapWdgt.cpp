#include "Widget/DungeonMapWdgt.h"

#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/DungeonMapGridWdgt.h"

void UDungeonMapWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UDungeonSubsys* DungeonSubsys = GetDungeonSubsys())
	{
		DungeonSubsys->OnDungeonBuilt.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleDungeonBuilt);
		DungeonSubsys->OnFloorChanged.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleFloorChanged);
		DungeonSubsys->OnCellEntered.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleCellEntered);
		DungeonSubsys->OnEdgeChanged.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleEdgeChanged);
		DungeonSubsys->OnMarkSurveyed.AddUniqueDynamic(this, &UDungeonMapWdgt::HandleMarkSurveyed);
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
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		TitleText->SetText(FText::GetEmpty());
		SummaryText->SetText(FText::GetEmpty());
		ValueText->SetText(FText::GetEmpty());
		if (FloorHintText)
		{
			FloorHintText->SetText(FText::GetEmpty());
			FloorHintText->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (NoticeText)
		{
			NoticeText->SetText(NoDungeonText);
			NoticeText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return;
	}

	UDungeonDefinitionDA* Definition = DungeonSubsys->GetDefinition();
	const FDungeonMapRecord& MapRecord = DungeonSubsys->GetMapRecord();
	const int32 Floor = GetViewedFloor();
	const int32 NumFloors = DungeonSubsys->GetNumFloors();
	const FDungeonFloorDef* FloorDef = Definition ? Definition->GetFloor(Floor) : nullptr;
	const FText FloorNumber = FText::AsNumber(Floor + 1);
	FFormatNamedArguments FloorArgs;
	FloorArgs.Add(TEXT("FloorNumber"), FloorNumber);
	const FText FloorName = (FloorDef && !FloorDef->DisplayName.IsEmpty())
		? FloorDef->DisplayName : FText::Format(FloorFallbackFormat, FloorArgs);

	FFormatNamedArguments TitleArgs;
	TitleArgs.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(TSoftObjectPtr<UDungeonDefinitionDA>(Definition)));
	TitleArgs.Add(TEXT("Floor"), FloorName);
	TitleArgs.Add(TEXT("FloorNumber"), FloorNumber);
	TitleArgs.Add(TEXT("NumFloors"), FText::AsNumber(NumFloors));
	TitleArgs.Add(TEXT("CurrentMark"), Floor == DungeonSubsys->GetCurrentFloor() ? CurrentFloorMarkText : FText::GetEmpty());
	TitleArgs.Add(TEXT("MapSeed"), FText::AsNumber(MapRecord.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
	TitleText->SetText(FText::Format(TitleFormat, TitleArgs));

	if (FloorHintText)
	{
		FloorHintText->SetText(FloorBrowseHintText);
		FloorHintText->SetVisibility(NumFloors > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	const FDungeonLayout* FloorLayout = DungeonSubsys->FindFloorLayout(Floor);
	const FDungeonFloorRecord* FloorRecord = DungeonSubsys->FindFloorRecord(Floor);
	const bool bHasFloorRecord = FloorLayout && FloorRecord;
	if (NoticeText)
	{
		NoticeText->SetText(bHasFloorRecord ? FText::GetEmpty() : UnvisitedFloorText);
		NoticeText->SetVisibility(bHasFloorRecord ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (bHasFloorRecord)
	{
		FFormatNamedArguments SummaryArgs;
		SummaryArgs.Add(TEXT("FloorCells"), FText::AsNumber(FloorRecord->VisitedCells.Num()));
		SummaryArgs.Add(TEXT("FloorMarks"), FText::AsNumber(FloorRecord->SurveyedMarks.Num()));
		SummaryArgs.Add(TEXT("FloorMarkTotal"), FText::AsNumber(FloorLayout->MarkPlacements.Num()));
		SummaryArgs.Add(TEXT("TotalCells"), FText::AsNumber(MapRecord.GetTotalVisitedCells()));
		SummaryArgs.Add(TEXT("TotalMarks"), FText::AsNumber(MapRecord.GetTotalSurveyedMarks()));
		SummaryText->SetText(FText::Format(SummaryFormat, SummaryArgs));
	}
	else
	{
		SummaryText->SetText(FText::GetEmpty());
	}

	const FMapValuation Value = UExpeditionSubsys::EvaluateMap(Definition, MapRecord, 0);
	FFormatNamedArguments ValueArgs;
	ValueArgs.Add(TEXT("Total"), FText::AsNumber(Value.Total));
	ValueArgs.Add(TEXT("CellGold"), FText::AsNumber(Value.CellGold));
	ValueArgs.Add(TEXT("MarkGold"), FText::AsNumber(Value.MarkGold));
	ValueText->SetText(FText::Format(ValueFormat, ValueArgs));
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
