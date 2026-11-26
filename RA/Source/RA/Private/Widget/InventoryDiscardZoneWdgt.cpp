#include "Widget/InventoryDiscardZoneWdgt.h"

#include "Component/InventoryComp.h"
#include "Widget/InventorySlotDDO.h"

#include "GameFramework/Pawn.h"

void UInventoryDiscardZoneWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	if (HighlightFrame)
	{
		HighlightFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UInventoryDiscardZoneWdgt::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragEnter(InGeometry, InDragDropEvent, InOperation);
	if (HighlightFrame && Cast<UInventorySlotDDO>(InOperation))
	{
		HighlightFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UInventoryDiscardZoneWdgt::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);
	if (HighlightFrame && Cast<UInventorySlotDDO>(InOperation))
	{
		HighlightFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UInventoryDiscardZoneWdgt::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UInventorySlotDDO* Drag = Cast<UInventorySlotDDO>(InOperation);
	if (!Drag)
	{
		return false;
	}
	if (HighlightFrame)
	{
		HighlightFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
	APawn* Pawn = GetOwningPlayerPawn();
	if (UInventoryComp* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComp>() : nullptr)
	{
		Inventory->DiscardSlot(Drag->Section, Drag->Index);
	}
	return true;
}
