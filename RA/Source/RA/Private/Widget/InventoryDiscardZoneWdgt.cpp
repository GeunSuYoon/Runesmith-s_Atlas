#include "Widget/InventoryDiscardZoneWdgt.h"

#include "Component/InventoryComp.h"
#include "Widget/InventorySlotDDO.h"

// 본문: T021

void UInventoryDiscardZoneWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UInventoryDiscardZoneWdgt::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragEnter(InGeometry, InDragDropEvent, InOperation);
}

void UInventoryDiscardZoneWdgt::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);
}

bool UInventoryDiscardZoneWdgt::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}
