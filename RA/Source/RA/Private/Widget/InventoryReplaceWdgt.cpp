#include "Widget/InventoryReplaceWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Item/LootDropAct.h"
#include "Widget/InventorySlotWdgt.h"

void UInventoryReplaceWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	if (CancelButton)
	{
		CancelButton->OnClicked.AddUniqueDynamic(this, &UInventoryReplaceWdgt::HandleCancelClicked);
	}
}

void UInventoryReplaceWdgt::Open(UInventoryComp* Inventory, ALootDropAct* Drop)
{
	InventoryComp = Inventory;
	PendingDrop = Drop;
	if (NewItemNameText)
	{
		const FPrimaryAssetId ItemId = IsValid(Drop) ? Drop->GetItemId() : FPrimaryAssetId();
		const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(ItemId);
		NewItemNameText->SetText(Item ? Item->DisplayName : FText::FromName(ItemId.PrimaryAssetName));
	}
	if (!SlotContainer)
	{
		return;
	}
	const int32 Count = Inventory ? Inventory->GetBackpackSlotCount() : 0;
	while (SlotWidgets.Num() > Count)
	{
		SlotWidgets.Pop()->RemoveFromParent();
	}
	while (SlotWidgetClass && SlotWidgets.Num() < Count)
	{
		UInventorySlotWdgt* SlotWidget = CreateWidget<UInventorySlotWdgt>(this, SlotWidgetClass);
		if (!SlotWidget || !SlotContainer->AddChild(SlotWidget))
		{
			break;
		}
		SlotWidget->SetDragEnabled(false);
		SlotWidget->OnSlotClicked.AddUObject(this, &UInventoryReplaceWdgt::HandleSlotClicked);
		SlotWidgets.Add(SlotWidget);
	}
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		SlotWidgets[Index]->SetSlot(EInventorySection::Backpack, Index, Inventory->GetSlot(EInventorySection::Backpack, Index));
		SlotWidgets[Index]->SetSelected(false);
	}
}

void UInventoryReplaceWdgt::HandleSlotClicked(UInventorySlotWdgt* SlotWidget)
{
	if (InventoryComp.IsValid() && PendingDrop.IsValid() && SlotWidget)
	{
		InventoryComp->ReplaceWithDrop(EInventorySection::Backpack, SlotWidget->GetIndex(), PendingDrop.Get());
	}
	Close();
}

void UInventoryReplaceWdgt::HandleCancelClicked()
{
	Close();
}

void UInventoryReplaceWdgt::Close()
{
	OnReplaceClosed.Broadcast();
}
