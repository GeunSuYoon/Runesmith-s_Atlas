#include "Widget/BackpackWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Widget/InventorySlotWdgt.h"

// 본문: T021 (M1 동작: 빈 칸만 만든다)

void UBackpackWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshBackpack();
}

void UBackpackWdgt::NativeDestruct()
{
	Super::NativeDestruct();
}

void UBackpackWdgt::RefreshBackpack()
{
	SyncSlotWidgets(SlotContainer, BackpackSlotCount, BackpackSlots);
	SyncSlotWidgets(SafePouchContainer, SafePouchSlotCount, SafePouchSlots);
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
		InOutSlots.Add(SlotWidget);
	}
}

void UBackpackWdgt::HandleInventoryChanged()
{
}

void UBackpackWdgt::HandleSlotClicked(UInventorySlotWdgt* SlotWidget)
{
}

void UBackpackWdgt::HandleSlotRightClicked(UInventorySlotWdgt* SlotWidget)
{
}

void UBackpackWdgt::RefreshSelection()
{
}

void UBackpackWdgt::HandleDiscardClicked()
{
}

void UBackpackWdgt::HandleMoveClicked()
{
}

void UBackpackWdgt::HandleUseClicked()
{
}
