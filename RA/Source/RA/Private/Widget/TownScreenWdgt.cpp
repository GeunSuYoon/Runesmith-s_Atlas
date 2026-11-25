#include "Widget/TownScreenWdgt.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/TownDepartEntryWdgt.h"
#include "Widget/TownStoredMapEntryWdgt.h"

void UTownScreenWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	SellPendingButton->OnClicked.AddUniqueDynamic(this, &UTownScreenWdgt::HandleSellPendingClicked);
	StorePendingButton->OnClicked.AddUniqueDynamic(this, &UTownScreenWdgt::HandleStorePendingClicked);
	BuildDepartEntries();
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownScreenWdgt::HandleTownStateChanged);
	}
	Refresh();
}

void UTownScreenWdgt::NativeDestruct()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownScreenWdgt::HandleTownStateChanged);
	}
	if (SellPendingButton)
	{
		SellPendingButton->OnClicked.RemoveDynamic(this, &UTownScreenWdgt::HandleSellPendingClicked);
	}
	if (StorePendingButton)
	{
		StorePendingButton->OnClicked.RemoveDynamic(this, &UTownScreenWdgt::HandleStorePendingClicked);
	}

	Super::NativeDestruct();
}

void UTownScreenWdgt::Refresh()
{
	if (const UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		RefreshGold(*Expedition);
		RefreshPending(*Expedition);
		RefreshStoredMaps(*Expedition);
		RefreshDepartEntries(*Expedition);
	}
}

UExpeditionSubsys* UTownScreenWdgt::GetExpeditionSubsys() const
{
	UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

void UTownScreenWdgt::RefreshGold(const UExpeditionSubsys& Expedition)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Gold"), FText::AsNumber(Expedition.GetGold()));
	GoldText->SetText(FText::Format(GoldFormat, Args));
}

void UTownScreenWdgt::RefreshPending(const UExpeditionSubsys& Expedition)
{
	if (!Expedition.HasPendingResult())
	{
		PendingSection->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FExpeditionResult& Result = Expedition.GetPendingResult();
	const FMapValuation Value = Expedition.EvaluatePendingMap();
	FFormatNamedArguments Args;
	Args.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(Result.Dungeon));
	Args.Add(TEXT("MapSeed"), FText::AsNumber(Result.Record.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
	Args.Add(TEXT("Cells"), FText::AsNumber(Value.VisitedCells));
	Args.Add(TEXT("CellGold"), FText::AsNumber(Value.CellGold));
	Args.Add(TEXT("Marks"), FText::AsNumber(Value.SurveyedMarks));
	Args.Add(TEXT("MarkGold"), FText::AsNumber(Value.MarkGold));
	Args.Add(TEXT("OpenedWalls"), FText::AsNumber(Value.OpenedWalls));
	Args.Add(TEXT("WallGold"), FText::AsNumber(Value.WallGold));
	Args.Add(TEXT("Quest"), FText::AsNumber(Value.QuestReward));
	Args.Add(TEXT("Total"), FText::AsNumber(Value.Total));

	const bool bCanStore = Expedition.CanStoreMap();
	PendingText->SetText(FText::Format(PendingFormat, Args));
	StorePendingButton->SetIsEnabled(bCanStore);
	if (StorageFullNotice)
	{
		StorageFullNotice->SetVisibility(bCanStore ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	PendingSection->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UTownScreenWdgt::RefreshStoredMaps(const UExpeditionSubsys& Expedition)
{
	const TArray<FStoredMap>& Maps = Expedition.GetStoredMaps();
	if (EmptyStorageNotice)
	{
		EmptyStorageNotice->SetVisibility(Maps.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!StoredMapEntryClass)
	{
		static bool bLoggedMissingClass = false;
		if (!bLoggedMissingClass)
		{
			UE_LOG(LogExpedition, Warning, TEXT("%s: StoredMapEntryClass가 설정되지 않았습니다."), *GetName());
			bLoggedMissingClass = true;
		}
		return;
	}

	while (StoredMapEntries.Num() > Maps.Num())
	{
		StoredMapEntries.Last()->RemoveFromParent();
		StoredMapEntries.Pop();
	}

	while (StoredMapEntries.Num() < Maps.Num())
	{
		UTownStoredMapEntryWdgt* Entry = CreateWidget<UTownStoredMapEntryWdgt>(this, StoredMapEntryClass);
		if (!Entry || !StoredMapList->AddChild(Entry))
		{
			break;
		}
		StoredMapEntries.Add(Entry);
	}

	const bool bCanDepart = Expedition.CanDepart();
	for (int32 Index = 0; Index < StoredMapEntries.Num(); ++Index)
	{
		const FStoredMap& Map = Maps[Index];
		StoredMapEntries[Index]->SetStoredMap(Map, Expedition.EvaluateStoredMap(Map.MapId), bCanDepart);
	}
}

void UTownScreenWdgt::RefreshDepartEntries(const UExpeditionSubsys& Expedition)
{
	const bool bCanDepart = Expedition.CanDepart();
	for (UTownDepartEntryWdgt* Entry : DepartEntries)
	{
		Entry->SetCanDepart(bCanDepart);
	}
}

void UTownScreenWdgt::BuildDepartEntries()
{
	DepartList->ClearChildren();
	DepartEntries.Reset();
	if (!DepartEntryClass)
	{
		UE_LOG(LogExpedition, Warning, TEXT("%s: DepartEntryClass가 설정되지 않았습니다."), *GetName());
		return;
	}

	for (const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon : GetDefault<UExpeditionDS>()->ExpeditionDungeons)
	{
		UTownDepartEntryWdgt* Entry = CreateWidget<UTownDepartEntryWdgt>(this, DepartEntryClass);
		if (!Entry || !DepartList->AddChild(Entry))
		{
			continue;
		}
		DepartEntries.Add(Entry);
		Entry->SetDungeon(Dungeon);
	}
}

void UTownScreenWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownScreenWdgt::HandleSellPendingClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->SellPendingMap();
	}
}

void UTownScreenWdgt::HandleStorePendingClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StorePendingMap();
	}
}
