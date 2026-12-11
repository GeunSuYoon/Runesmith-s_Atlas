#include "Widget/InventorySlotWdgt.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Component/InventoryComp.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/InventorySlotDDO.h"

FReply UInventorySlotWdgt::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}
	bPressed = true;
	if (bDragEnabled && !Stack.IsEmpty())
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply.CaptureMouse(TakeWidget());
	}
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UInventorySlotWdgt::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !bPressed)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}
	bPressed = false;
	if (InGeometry.IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		OnSlotClicked.Broadcast(this);
	}
	return FReply::Handled().ReleaseMouseCapture();
}

void UInventorySlotWdgt::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	if (!bPressed || !bDragEnabled || Stack.IsEmpty())
	{
		return;
	}
	bPressed = false;
	UInventorySlotDDO* Drag = NewObject<UInventorySlotDDO>(this);
	Drag->Section = Section;
	Drag->Index = Index;
	Drag->bFromStorage = bStorageSlot;
	Drag->ItemId = Stack.ItemId;
	Drag->Count = Stack.Count;
	Drag->Pivot = EDragPivot::MouseDown;
	if (DragVisualClass)
	{
		if (UInventorySlotWdgt* Visual = CreateWidget<UInventorySlotWdgt>(this, DragVisualClass))
		{
			Visual->SetSlot(Section, Index, Stack);
			Visual->SetSelected(false);
			Visual->SetVisibility(ESlateVisibility::HitTestInvisible);
			Drag->DefaultDragVisual = Visual;
		}
	}
	OutOperation = Drag;
}

bool UInventorySlotWdgt::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UInventorySlotDDO* Drag = Cast<UInventorySlotDDO>(InOperation);
	if (!Drag || !bDragEnabled)
	{
		return false;
	}
	if (bStorageSlot || Drag->bFromStorage)
	{
		// 거점 창고 ↔ 거점 인벤토리 (M3-4)
		const UGameInstance* Game = GetGameInstance();
		UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
		if (!Town || (bStorageSlot && Drag->bFromStorage))
		{
			return bStorageSlot && Drag->bFromStorage;
		}
		if (bStorageSlot)
		{
			Town->MoveCarriedToStorage(Drag->Section, Drag->Index);
		}
		else
		{
			Town->MoveStorageToCarried(Drag->ItemId, Drag->Count, Section, Index);
		}
		return true;
	}
	if (Drag->Section == Section && Drag->Index == Index)
	{
		return false;
	}
	APawn* Pawn = GetOwningPlayerPawn();
	if (UInventoryComp* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComp>() : nullptr)
	{
		Inventory->MoveSlot(Drag->Section, Drag->Index, Section, Index);
		return true;
	}
	return false;
}

void UInventorySlotWdgt::SetStorageSlot(int32 InIndex, const FItemStack& InStack)
{
	SetSlot(EInventorySection::Backpack, InIndex, InStack);
	bStorageSlot = true;
}

void UInventorySlotWdgt::SetSlot(EInventorySection InSection, int32 InIndex, const FItemStack& InStack)
{
	bStorageSlot = false;
	Section = InSection;
	Index = InIndex;
	Stack = InStack;
	const UItemDefinitionDA* Item = Stack.IsEmpty() ? nullptr : UItemDefinitionDA::Resolve(Stack.ItemId);
	if (Icon)
	{
		UTexture2D* Texture = Item ? Item->Icon.Get() : nullptr;
		Icon->SetBrushFromTexture(Texture);
		Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountText)
	{
		const bool bShowCount = !Stack.IsEmpty() && Stack.Count > 1;
		CountText->SetText(bShowCount ? FText::AsNumber(Stack.Count) : FText::GetEmpty());
		CountText->SetVisibility(bShowCount ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (NameText)
	{
		NameText->SetText(Item ? Item->DisplayName : FText::GetEmpty());
	}
	if (KeyText)
	{
		const bool bQuickSlot = Section == EInventorySection::QuickSlot && Index >= 0;
		KeyText->SetText(bQuickSlot ? FText::AsNumber(Index + 1) : FText::GetEmpty());
		KeyText->SetVisibility(bQuickSlot ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UInventorySlotWdgt::SetSelected(bool bSelected)
{
	if (SelectedFrame)
	{
		SelectedFrame->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
