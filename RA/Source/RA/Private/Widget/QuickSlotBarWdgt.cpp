#include "Widget/QuickSlotBarWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/PanelWidget.h"
#include "Widget/InventorySlotWdgt.h"

void UQuickSlotBarWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Refresh();
}

void UQuickSlotBarWdgt::NativeDestruct()
{
	BindInventory(nullptr);
	Super::NativeDestruct();
}

void UQuickSlotBarWdgt::BindInventory(UInventoryComp* Inventory)
{
	if (InventoryComp.Get() == Inventory)
	{
		return;
	}
	if (InventoryComp.IsValid())
	{
		InventoryComp->OnInventoryChanged.RemoveDynamic(this, &UQuickSlotBarWdgt::HandleInventoryChanged);
	}
	InventoryComp = Inventory;
	if (Inventory)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UQuickSlotBarWdgt::HandleInventoryChanged);
	}
	Refresh();
}

void UQuickSlotBarWdgt::Refresh()
{
	if (!SlotContainer)
	{
		return;
	}
	const UInventoryComp* Inventory = InventoryComp.Get();
	const int32 Count = Inventory ? Inventory->GetQuickSlotCount() : 0;
	while (SlotWidgets.Num() > Count)
	{
		SlotWidgets.Last()->RemoveFromParent();
		SlotWidgets.Pop();
	}
	while (SlotWidgetClass && SlotWidgets.Num() < Count)
	{
		UInventorySlotWdgt* SlotWidget = CreateWidget<UInventorySlotWdgt>(this, SlotWidgetClass);
		if (!SlotWidget || !SlotContainer->AddChild(SlotWidget))
		{
			break;
		}
		SlotWidget->SetDragEnabled(false);
		SlotWidgets.Add(SlotWidget);
	}
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		SlotWidgets[Index]->SetSlot(EInventorySection::QuickSlot, Index,
			Inventory ? Inventory->GetSlot(EInventorySection::QuickSlot, Index) : FItemStack());
	}
}

void UQuickSlotBarWdgt::HandleInventoryChanged()
{
	Refresh();
}
