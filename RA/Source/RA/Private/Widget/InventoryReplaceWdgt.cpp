#include "Widget/InventoryReplaceWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Item/LootDropAct.h"
#include "Widget/InventorySlotWdgt.h"

// 본문: T021

void UInventoryReplaceWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UInventoryReplaceWdgt::Open(UInventoryComp* Inventory, ALootDropAct* Drop)
{
	InventoryComp = Inventory;
	PendingDrop = Drop;
}

void UInventoryReplaceWdgt::HandleSlotClicked(UInventorySlotWdgt* SlotWidget)
{
}

void UInventoryReplaceWdgt::HandleCancelClicked()
{
}

void UInventoryReplaceWdgt::Close()
{
	OnReplaceClosed.Broadcast();
}
