#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/InventoryData.h"
#include "InventorySlotWdgt.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UInventorySlotWdgt;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventorySlotClicked, UInventorySlotWdgt*);

/**
 * 배낭·안전 주머니 칸 하나 (M2-5, WBP_Inventory_Slot). 본문 T021.
 * 부모 위젯(UBackpackWdgt, UInventoryReplaceWdgt)이 만들어 SetSlot으로 채우고 클릭 델리게이트를 듣는다.
 * 버튼 없이 칸 자신이 마우스를 받는다(드래그와 클릭을 함께 받기 위해). WBP 루트는 Visible이어야 한다.
 *
 * 동작 계약
 * - NativeOnMouseButtonDown(왼쪽): bDragEnabled이고 칸이 비어 있지 않으면 DetectDragIfPressed(왼쪽), 아니면 Handled. 눌림을 기억한다.
 * - NativeOnMouseButtonUp(왼쪽): 눌린 상태였고 끌기가 시작되지 않았으면 OnSlotClicked.Broadcast(this). 눌림을 지운다.
 * - NativeOnDragDetected: UInventorySlotDDO(Section·Index = 이 칸, DefaultDragVisual = DragVisualClass로 만든 칸 위젯에 같은 SetSlot,
 *   없으면 nullptr, Pivot MouseDown) 생성. 눌림을 지운다.
 * - NativeOnDrop: UInventorySlotDDO이고 다른 칸이면 소유 폰의 UInventoryComp::MoveSlot(끈 칸 → 이 칸) → true. 아니면 false.
 *   거점 창고 칸(SetStorageSlot, M3-4): 창고 칸에서 끈 것을 배낭 칸에 놓으면 UTownSubsys::MoveStorageToCarried(아이템, 개수, 이 칸),
 *   배낭 칸에서 끈 것을 창고 칸에 놓으면 UTownSubsys::MoveCarriedToStorage(끈 칸). 창고 칸끼리는 아무 일도 없다.
 * - SetSlot(Section, Index, Stack): 값을 기억한다. 빈 칸이면 Icon 숨김·CountText 숨김·NameText 비움.
 *   아니면 UItemDefinitionDA::Resolve(Stack.ItemId)의 Icon(없으면 숨김)·DisplayName(NameText)·개수(2 이상일 때만 CountText).
 * - SetSelected(b): SelectedFrame(있으면) 보이기/숨기기.
 * 버리기는 칸 밖 버리기 구역(UInventoryDiscardZoneWdgt)에 놓아서 한다(2026-11-26 사용자 결정).
 * 문구·글꼴·배치는 WBP. 매 프레임 갱신하지 않는다.
 */
UCLASS(Abstract)
class RA_API UInventorySlotWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSlot(EInventorySection InSection, int32 InIndex, const FItemStack& InStack);

	/** 거점 창고 칸으로 쓴다(M3-4). 개수는 MaxStack을 넘을 수 있다. 끌면 DDO의 bFromStorage */
	void SetStorageSlot(int32 InIndex, const FItemStack& InStack);
	bool IsStorageSlot() const { return bStorageSlot; }
	void SetSelected(bool bSelected);

	/** false면 끌 수 없다(교체 팝업의 칸 등) */
	void SetDragEnabled(bool bEnabled) { bDragEnabled = bEnabled; }

	EInventorySection GetSection() const { return Section; }
	int32 GetIndex() const { return Index; }
	const FItemStack& GetStack() const { return Stack; }

	FOnInventorySlotClicked OnSlotClicked;

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** 퀵슬롯 칸이면 키 번호(1·2·3), 아니면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KeyText;

	/** 선택 표시(테두리 등) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedFrame;

	/** 끄는 동안 커서에 붙는 위젯(보통 WBP_Inventory_Slot 자신). 비우면 표시 없이 끈다 */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<UInventorySlotWdgt> DragVisualClass;

private:
	EInventorySection Section = EInventorySection::Backpack;
	int32 Index = INDEX_NONE;
	FItemStack Stack;
	bool bDragEnabled = true;
	bool bPressed = false;
	bool bStorageSlot = false;
};
