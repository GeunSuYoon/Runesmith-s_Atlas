#include "Widget/BackpackWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Widget/InventorySlotWdgt.h"

#include "Abilities/GameplayAbility.h"
#include "GameFramework/Pawn.h"

void UBackpackWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	APawn* Pawn = GetOwningPlayerPawn();
	InventoryComp = Pawn ? Pawn->FindComponentByClass<UInventoryComp>() : nullptr;
	if (InventoryComp.IsValid())
	{
		InventoryComp->OnInventoryChanged.AddUniqueDynamic(this, &UBackpackWdgt::HandleInventoryChanged);
	}
	if (PlaceholderText)
	{
		PlaceholderText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (DiscardButton)
	{
		DiscardButton->OnClicked.AddUniqueDynamic(this, &UBackpackWdgt::HandleDiscardClicked);
	}
	if (MoveButton)
	{
		MoveButton->OnClicked.AddUniqueDynamic(this, &UBackpackWdgt::HandleMoveClicked);
	}
	if (UseButton)
	{
		UseButton->OnClicked.AddUniqueDynamic(this, &UBackpackWdgt::HandleUseClicked);
	}
	RefreshBackpack();
}

void UBackpackWdgt::NativeDestruct()
{
	if (InventoryComp.IsValid())
	{
		InventoryComp->OnInventoryChanged.RemoveDynamic(this, &UBackpackWdgt::HandleInventoryChanged);
	}
	InventoryComp.Reset();
	bHasSelection = false;
	if (DiscardButton)
	{
		DiscardButton->OnClicked.RemoveDynamic(this, &UBackpackWdgt::HandleDiscardClicked);
	}
	if (MoveButton)
	{
		MoveButton->OnClicked.RemoveDynamic(this, &UBackpackWdgt::HandleMoveClicked);
	}
	if (UseButton)
	{
		UseButton->OnClicked.RemoveDynamic(this, &UBackpackWdgt::HandleUseClicked);
	}
	Super::NativeDestruct();
}

void UBackpackWdgt::RefreshBackpack()
{
	UInventoryComp* Inventory = InventoryComp.Get();
	SyncSlotWidgets(SlotContainer, Inventory ? Inventory->GetBackpackSlotCount() : BackpackSlotCount, BackpackSlots);
	SyncSlotWidgets(SafePouchContainer, Inventory ? Inventory->GetSafePouchSlotCount() : SafePouchSlotCount, SafePouchSlots);
	SyncSlotWidgets(QuickSlotContainer, Inventory ? Inventory->GetQuickSlotCount() : 0, QuickSlotWidgets);
	for (EInventorySection Section : { EInventorySection::Backpack, EInventorySection::SafePouch, EInventorySection::QuickSlot })
	{
		const auto& Slots = Section == EInventorySection::Backpack ? BackpackSlots
			: Section == EInventorySection::SafePouch ? SafePouchSlots : QuickSlotWidgets;
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			Slots[Index]->SetSlot(Section, Index, Inventory ? Inventory->GetSlot(Section, Index) : FItemStack());
		}
	}
	if (bHasSelection && (!Inventory || Inventory->GetSlot(SelectedSection, SelectedIndex).IsEmpty()))
	{
		bHasSelection = false;
	}
	RefreshSelection();
}

void UBackpackWdgt::SyncSlotWidgets(UPanelWidget* Container, int32 Count, TArray<TObjectPtr<UInventorySlotWdgt>>& InOutSlots)
{
	if (!Container)
	{
		return;
	}

	Count = FMath::Max(Count, 0);
	while (InOutSlots.Num() > Count)
	{
		InOutSlots.Last()->RemoveFromParent();
		InOutSlots.Pop();
	}

	while (SlotWidgetClass && InOutSlots.Num() < Count)
	{
		UInventorySlotWdgt* SlotWidget = CreateWidget<UInventorySlotWdgt>(this, SlotWidgetClass);
		if (!SlotWidget || !Container->AddChild(SlotWidget))
		{
			break;
		}
		SlotWidget->OnSlotClicked.AddUObject(this, &UBackpackWdgt::HandleSlotClicked);
		InOutSlots.Add(SlotWidget);
	}
}

void UBackpackWdgt::HandleInventoryChanged()
{
	RefreshBackpack();
}

void UBackpackWdgt::HandleSlotClicked(UInventorySlotWdgt* SlotWidget)
{
	if (!SlotWidget)
	{
		return;
	}
	const bool bSameSlot = bHasSelection && SelectedSection == SlotWidget->GetSection() && SelectedIndex == SlotWidget->GetIndex();
	SelectedSection = SlotWidget->GetSection();
	SelectedIndex = SlotWidget->GetIndex();
	bHasSelection = !bSameSlot && !SlotWidget->GetStack().IsEmpty();
	RefreshSelection();
}

void UBackpackWdgt::RefreshSelection()
{
	for (const auto* Slots : { &BackpackSlots, &SafePouchSlots, &QuickSlotWidgets })
	{
		for (UInventorySlotWdgt* SlotWidget : *Slots)
		{
			SlotWidget->SetSelected(bHasSelection && SlotWidget->GetSection() == SelectedSection && SlotWidget->GetIndex() == SelectedIndex);
		}
	}
	const UItemDefinitionDA* Item = nullptr;
	if (bHasSelection && InventoryComp.IsValid())
	{
		Item = UItemDefinitionDA::Resolve(InventoryComp->GetSlot(SelectedSection, SelectedIndex).ItemId);
	}
	if (SelectedNameText)
	{
		SelectedNameText->SetText(Item ? Item->DisplayName : FText::GetEmpty());
	}
	if (SelectedDescriptionText)
	{
		SelectedDescriptionText->SetText(Item ? Item->Description : FText::GetEmpty());
	}
	const ESlateVisibility ActionsVisibility = bHasSelection ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	if (DiscardButton)
	{
		DiscardButton->SetVisibility(ActionsVisibility);
	}
	if (MoveButton)
	{
		MoveButton->SetVisibility(ActionsVisibility);
	}
	if (UseButton)
	{
		const bool bCanUse = Item && Item->IsUsableConsumable();
		UseButton->SetVisibility(bCanUse ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UBackpackWdgt::HandleDiscardClicked()
{
	if (bHasSelection && InventoryComp.IsValid())
	{
		InventoryComp->DiscardSlot(SelectedSection, SelectedIndex);
	}
}

void UBackpackWdgt::HandleMoveClicked()
{
	if (!bHasSelection || !InventoryComp.IsValid())
	{
		return;
	}
	const EInventorySection Target = SelectedSection == EInventorySection::Backpack ? EInventorySection::SafePouch : EInventorySection::Backpack;
	// 퀵슬롯 칸은 배낭으로 내린다. 맞바꿀 때 배낭 쪽 아이템이 소모품이 아니면 MoveSlot이 막는다.
	const TArray<FItemStack>& Slots = InventoryComp->GetSlots(Target);
	if (Slots.IsEmpty())
	{
		return;
	}
	const int32 Empty = Slots.IndexOfByPredicate([](const FItemStack& Entry) { return Entry.IsEmpty(); });
	const int32 TargetIndex = Empty == INDEX_NONE ? 0 : Empty;
	if (InventoryComp->MoveSlot(SelectedSection, SelectedIndex, Target, TargetIndex))
	{
		SelectedSection = Target;
		SelectedIndex = TargetIndex;
		bHasSelection = true;
		RefreshSelection();
	}
}

void UBackpackWdgt::HandleUseClicked()
{
	if (bHasSelection && InventoryComp.IsValid())
	{
		InventoryComp->UseSlot(SelectedSection, SelectedIndex);
	}
}
