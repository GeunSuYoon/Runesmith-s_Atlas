#include "Widget/InventorySlotWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"

// 본문: T021

void UInventorySlotWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

FReply UInventorySlotWdgt::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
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

void UInventorySlotWdgt::HandleSlotButtonClicked()
{
}
