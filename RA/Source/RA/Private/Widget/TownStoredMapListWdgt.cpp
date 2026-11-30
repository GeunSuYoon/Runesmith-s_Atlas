#include "Widget/TownStoredMapListWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/TownStoredMapEntryWdgt.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownStoredMapListWdgt::Refresh()
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	const TArray<FStoredMap>* Maps = Expedition ? &Expedition->GetStoredMaps() : nullptr;
	const int32 MapCount = Maps ? Maps->Num() : 0;

	while (Entries.Num() > MapCount)
	{
		Entries.Last()->RemoveFromParent();
		Entries.Pop();
	}
	while (EntryContainer && EntryClass && Entries.Num() < MapCount)
	{
		UTownStoredMapEntryWdgt* Entry = CreateWidget<UTownStoredMapEntryWdgt>(this, EntryClass);
		if (!Entry || !EntryContainer->AddChild(Entry))
		{
			break;
		}
		Entries.Add(Entry);
	}

	if (Expedition)
	{
		const bool bCanDepart = Expedition->CanDepart();
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			const FStoredMap& Map = (*Maps)[Index];
			Entries[Index]->SetStoredMap(Map, Expedition->EvaluateStoredMap(Map.MapId), bCanDepart);
		}
	}

	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(MapCount == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountValue)
	{
		CountValue->SetText(FText::AsNumber(MapCount));
	}
	if (MaxValue)
	{
		MaxValue->SetText(FText::AsNumber(GetDefault<UExpeditionDS>()->MaxStoredMaps));
	}
}

void UTownStoredMapListWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownStoredMapListWdgt::HandleTownStateChanged);
		}
	}
	Refresh();
}

void UTownStoredMapListWdgt::NativeDestruct()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownStoredMapListWdgt::HandleTownStateChanged);
		}
	}
	Super::NativeDestruct();
}

void UTownStoredMapListWdgt::HandleTownStateChanged()
{
	Refresh();
}
