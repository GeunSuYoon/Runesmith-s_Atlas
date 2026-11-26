#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryReplaceWdgt.generated.h"

class ALootDropAct;
class UButton;
class UInventoryComp;
class UInventorySlotWdgt;
class UPanelWidget;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE(FOnInventoryReplaceClosed);

/**
 * 배낭이 가득 찼을 때 교체 팝업 (M2-5, README 6.1 "버리고 교체할 슬롯을 선택하세요", WBP_Inventory_Replace). 본문 T021.
 * ARAPC가 UInventoryComp::OnPickupBlocked를 받아 띄운다. 안내 문구는 WBP에 적고 C++는 새 아이템 이름만 넣는다.
 *
 * 동작 계약
 * - Open(Inventory, Drop): 기억하고 NewItemNameText(있으면)에 Drop 아이템의 DisplayName(정의가 없으면 ItemId 이름)을 넣는다.
 *   SlotContainer에 배낭 칸 수만큼 SlotWidgetClass 칸을 맞추고(다시 쓰기, SetDragEnabled(false)) 배낭 내용으로 SetSlot, 칸 OnSlotClicked를 구독한다.
 * - 칸 클릭: Inventory->ReplaceWithDrop(Backpack, 칸 번호, Drop) → Close.
 * - CancelButton: Close (아이템은 바닥에 남는다. 다시 E로 주울 수 있다).
 * - Close: OnReplaceClosed.Broadcast(). 위젯을 내리는 것은 ARAPC가 한다.
 * - Drop이 이미 사라졌으면(약한 포인터 무효) 칸 클릭은 Close만 한다.
 */
UCLASS(Abstract)
class RA_API UInventoryReplaceWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void Open(UInventoryComp* Inventory, ALootDropAct* Drop);

	FOnInventoryReplaceClosed OnReplaceClosed;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NewItemNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CancelButton;

	/** 칸 위젯 (WBP_Inventory_Slot) */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<UInventorySlotWdgt> SlotWidgetClass;

private:
	void HandleSlotClicked(UInventorySlotWdgt* SlotWidget);

	UFUNCTION()
	void HandleCancelClicked();

	void Close();

	TWeakObjectPtr<UInventoryComp> InventoryComp;
	TWeakObjectPtr<ALootDropAct> PendingDrop;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> SlotWidgets;
};
