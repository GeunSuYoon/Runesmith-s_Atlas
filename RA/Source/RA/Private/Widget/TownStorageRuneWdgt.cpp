#include "Widget/TownStorageRuneWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/RuneSocketSlotWdgt.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownStorageRuneWdgt::Refresh()
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	const FTownState EmptyTown;
	const FTownState& Town = Expedition ? Expedition->GetTownState() : EmptyTown;

	const auto RefreshSlots = [this](UPanelWidget* Panel, const TArray<FPrimaryAssetId>& Runes,
		TArray<TObjectPtr<URuneSocketSlotWdgt>>& Slots)
	{
		if (!Panel)
		{
			return;
		}

		while (Slots.Num() > Runes.Num())
		{
			Slots.Last()->RemoveFromParent();
			Slots.Pop();
		}
		while (SlotClass && Slots.Num() < Runes.Num())
		{
			URuneSocketSlotWdgt* Slot = CreateWidget<URuneSocketSlotWdgt>(this, SlotClass);
			if (!Slot || !Panel->AddChild(Slot))
			{
				break;
			}
			Slots.Add(Slot);
		}

		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const FPrimaryAssetId& RuneId = Runes[Index];
			URuneDefinitionDA* Rune = RuneId.IsValid()
				? Cast<URuneDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(RuneId).TryLoad()) : nullptr;
			URuneSocketSlotWdgt* Slot = Slots[Index];
			Slot->SetSocket(Index, ERuneSocketState::Owned, Rune);
			Slot->SetClickable(false);
			Slot->SetSelected(false);
		}
	};

	RefreshSlots(OwnedRuneList, Town.OwnedRunes, OwnedSlots);
	RefreshSlots(UnlockedRuneList, Town.UnlockedRunes, UnlockedSlots);
	if (OwnedCountValue)
	{
		OwnedCountValue->SetText(FText::AsNumber(Town.OwnedRunes.Num()));
	}
	if (EmptyOwnedNotice)
	{
		EmptyOwnedNotice->SetVisibility(Town.OwnedRunes.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownStorageRuneWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownStorageRuneWdgt::HandleTownStateChanged);
		}
	}
	Refresh();
}

void UTownStorageRuneWdgt::NativeDestruct()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownStorageRuneWdgt::HandleTownStateChanged);
		}
	}
	Super::NativeDestruct();
}

void UTownStorageRuneWdgt::HandleTownStateChanged()
{
	Refresh();
}
