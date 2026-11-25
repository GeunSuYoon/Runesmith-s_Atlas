#include "Widget/DungeonMapInfoWdgt.h"

#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/DungeonLayout.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"

void UDungeonMapInfoWdgt::Refresh(int32 FloorIndex)
{
	const UDungeonSubsys* DungeonSubsys = GetDungeonSubsys();
	if (!DungeonSubsys || !DungeonSubsys->HasDungeon())
	{
		for (UTextBlock* Block : { DungeonNameValue.Get(), FloorNameValue.Get(), FloorNumberValue.Get(), NumFloorsValue.Get(),
			MapSeedValue.Get(), FloorCellsValue.Get(), FloorMarksValue.Get(), FloorMarkTotalValue.Get(),
			TotalCellsValue.Get(), TotalMarksValue.Get(), TotalGoldValue.Get(), CellGoldValue.Get(), MarkGoldValue.Get(),
			OpenedWallsValue.Get(), WallGoldValue.Get() })
		{
			SetValue(Block, FText::GetEmpty());
		}
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UDungeonDefinitionDA* Definition = DungeonSubsys->GetDefinition();
	const FDungeonMapRecord& MapRecord = DungeonSubsys->GetMapRecord();
	const int32 NumFloors = DungeonSubsys->GetNumFloors();
	const int32 Floor = FMath::Clamp(FloorIndex, 0, FMath::Max(NumFloors - 1, 0));

	// 던전·층
	SetValue(DungeonNameValue, UDungeonDefinitionDA::GetDisplayNameSafe(TSoftObjectPtr<UDungeonDefinitionDA>(Definition)));
	const FText FloorNumber = FText::AsNumber(Floor + 1);
	const FDungeonFloorDef* FloorDef = Definition ? Definition->GetFloor(Floor) : nullptr;
	if (FloorDef && !FloorDef->DisplayName.IsEmpty())
	{
		SetValue(FloorNameValue, FloorDef->DisplayName);
	}
	else
	{
		FFormatNamedArguments FloorArgs;
		FloorArgs.Add(TEXT("FloorNumber"), FloorNumber);
		SetValue(FloorNameValue, FText::Format(FloorFallbackFormat, FloorArgs));
	}
	SetValue(FloorNumberValue, FloorNumber);
	SetValue(NumFloorsValue, FText::AsNumber(NumFloors));
	SetShown(CurrentFloorMark, Floor == DungeonSubsys->GetCurrentFloor());
	SetValue(MapSeedValue, FText::AsNumber(MapRecord.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));

	// 이 층 (안 가 본 층이면 숨긴다)
	const FDungeonLayout* FloorLayout = DungeonSubsys->FindFloorLayout(Floor);
	const FDungeonFloorRecord* FloorRecord = DungeonSubsys->FindFloorRecord(Floor);
	const bool bHasFloorRecord = FloorLayout && FloorRecord;
	SetShown(FloorStatsPanel, bHasFloorRecord);
	SetValue(FloorCellsValue, bHasFloorRecord ? FText::AsNumber(FloorRecord->VisitedCells.Num()) : FText::GetEmpty());
	SetValue(FloorMarksValue, bHasFloorRecord ? FText::AsNumber(FloorRecord->SurveyedMarks.Num()) : FText::GetEmpty());
	SetValue(FloorMarkTotalValue, bHasFloorRecord ? FText::AsNumber(FloorLayout->MarkPlacements.Num()) : FText::GetEmpty());

	// 전체
	SetValue(TotalCellsValue, FText::AsNumber(MapRecord.GetTotalVisitedCells()));
	SetValue(TotalMarksValue, FText::AsNumber(MapRecord.GetTotalSurveyedMarks()));

	// 지도 값어치
	const FMapValuation Value = UExpeditionSubsys::EvaluateMap(Definition, MapRecord, 0);
	SetValue(OpenedWallsValue, FText::AsNumber(Value.OpenedWalls));
	SetValue(TotalGoldValue, FText::AsNumber(Value.Total));
	SetValue(CellGoldValue, FText::AsNumber(Value.CellGold));
	SetValue(MarkGoldValue, FText::AsNumber(Value.MarkGold));
	SetValue(WallGoldValue, FText::AsNumber(Value.WallGold));
}

UDungeonSubsys* UDungeonMapInfoWdgt::GetDungeonSubsys() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
}

void UDungeonMapInfoWdgt::SetValue(UTextBlock* Block, const FText& Text)
{
	if (Block)
	{
		Block->SetText(Text);
	}
}

void UDungeonMapInfoWdgt::SetShown(UWidget* Target, bool bShown)
{
	if (Target)
	{
		Target->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
