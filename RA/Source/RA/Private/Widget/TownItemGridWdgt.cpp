#include "Widget/TownItemGridWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ShopDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/TownItemEntryWdgt.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownItemGridWdgt::Refresh()
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	const bool bFromLoadout = Source == ETownItemSource::PreparedLoadout;
	const bool bCanUseTown = Town && Town->CanUseTown();
	const bool bSelling = Action == ETownItemAction::Sell;
	const bool bPreparing = Action == ETownItemAction::Prepare;
	const bool bUnpreparing = Action == ETownItemAction::Unprepare;
	FText Label;
	if (bSelling)
	{
		Label = SellLabel;
	}
	else if (bPreparing)
	{
		Label = PrepareLabel;
	}
	else if (bUnpreparing)
	{
		Label = UnprepareLabel;
	}

	int32 RowCount = 0;
	if (Town && EntryContainer && EntryClass)
	{
		const TArray<FItemStack>& Stacks = bFromLoadout ? Town->GetPreparedLoadout() : Town->GetTownItems();
		for (int32 StackIndex = 0; StackIndex < Stacks.Num(); ++StackIndex)
		{
			const FItemStack& Stack = Stacks[StackIndex];
			if (Stack.IsEmpty())
			{
				continue;
			}

			const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(Stack.ItemId);
			if (!CategoryFilter.IsEmpty() && (!Definition || !CategoryFilter.Contains(Definition->Category)))
			{
				continue;
			}

			if (RowCount == Entries.Num())
			{
				UTownItemEntryWdgt* Entry = CreateWidget<UTownItemEntryWdgt>(this, EntryClass);
				if (!Entry || !EntryContainer->AddChild(Entry))
				{
					break;
				}
				Entry->OnActionClicked.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleEntryAction);
				Entries.Add(Entry);
			}

			const int32 Price = bSelling && Definition ? Definition->SellPrice : 0;
			const bool bCanSell = bSelling && !bFromLoadout && Shop && Shop->bBuysItems && Price > 0;
			const bool bCanPrepare = bPreparing && !bFromLoadout && Definition && Definition->Category == EItemCategory::Consumable;
			const bool bCanUnprepare = bUnpreparing && bFromLoadout;
			UTownItemEntryWdgt* Entry = Entries[RowCount++];
			Entry->SetEntry(StackIndex, Stack, Definition, Price);
			Entry->SetAction(Label, bCanUseTown && (bCanSell || bCanPrepare || bCanUnprepare));
		}
	}

	while (Entries.Num() > RowCount)
	{
		UTownItemEntryWdgt* Entry = Entries.Pop();
		Entry->OnActionClicked.RemoveDynamic(this, &UTownItemGridWdgt::HandleEntryAction);
		Entry->RemoveFromParent();
	}
	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(RowCount == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountValue)
	{
		CountValue->SetText(FText::AsNumber(RowCount));
	}
}

void UTownItemGridWdgt::SetShop(const UShopDefinitionDA* InShop)
{
	if (Shop != InShop)
	{
		Shop = InShop;
		Refresh();
	}
}

void UTownItemGridWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleTownStateChanged);
		}
	}
	Refresh();
}

void UTownItemGridWdgt::NativeDestruct()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownItemGridWdgt::HandleTownStateChanged);
		}
	}
	Super::NativeDestruct();
}

void UTownItemGridWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownItemGridWdgt::HandleEntryAction(int32 EntryIndex)
{
	const UGameInstance* GameInstance = GetGameInstance();
	UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Town || !Town->CanUseTown())
	{
		return;
	}

	const bool bFromLoadout = Source == ETownItemSource::PreparedLoadout;
	const TArray<FItemStack>& Stacks = bFromLoadout ? Town->GetPreparedLoadout() : Town->GetTownItems();
	if (!Stacks.IsValidIndex(EntryIndex) || Stacks[EntryIndex].IsEmpty())
	{
		return;
	}

	switch (Action)
	{
	case ETownItemAction::Sell:
		if (!bFromLoadout && Shop)
		{
			Town->SellItem(Shop, Stacks[EntryIndex].ItemId, 1);
		}
		break;
	case ETownItemAction::Prepare:
		if (!bFromLoadout)
		{
			Town->PrepareLoadoutItem(Stacks[EntryIndex].ItemId, 1);
		}
		break;
	case ETownItemAction::Unprepare:
		if (bFromLoadout)
		{
			Town->UnprepareLoadoutSlot(EntryIndex, 1);
		}
		break;
	default:
		break;
	}
}
