#include "Widget/InventorySlotWdgt.h"

#include "Component/InventoryComp.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Widget/InventorySlotDDO.h"

// 본문: T021

FReply UInventorySlotWdgt::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UInventorySlotWdgt::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UInventorySlotWdgt::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
}

bool UInventorySlotWdgt::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}

void UInventorySlotWdgt::SetSlot(EInventorySection InSection, int32 InIndex, const FItemStack& InStack)
{
	Section = InSection;
	Index = InIndex;
	Stack = InStack;
}

void UInventorySlotWdgt::SetSelected(bool bSelected)
{
}
