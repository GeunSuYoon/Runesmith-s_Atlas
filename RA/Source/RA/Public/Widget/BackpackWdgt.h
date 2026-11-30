#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/InventoryData.h"
#include "BackpackWdgt.generated.h"

class UButton;
class UInventoryComp;
class UInventorySlotWdgt;
class UPanelWidget;
class UTextBlock;

/**
 * 탐사 배낭 (README 6.1: 배낭 칸 + 안전 주머니). 클릭으로 선택 → [버리기]·[사용], 드래그 앤 드롭으로 옮기기·버리기(2026-11-26 사용자 결정).
 * Tab 지도 화면 오른쪽에 놓인다(UDungeonMapWdgt::Backpack).
 * WBP_Backpack이 컨테이너·버튼을 미리 만들어 두고, 칸 위젯(SlotWidgetClass = WBP_Inventory_Slot)은 RefreshBackpack이 개수만큼 맞춘다.
 * 매 프레임 갱신하지 않는다. UInventoryComp::OnInventoryChanged에서만 갱신하고, 칸 위젯은 다시 쓴다. 본문 T021(M2-5).
 *
 * 동작 계약
 * - NativeConstruct: 소유 플레이어 폰의 UInventoryComp를 찾아 OnInventoryChanged를 구독하고 RefreshBackpack.
 *   버튼(있으면) DiscardButton·MoveButton·UseButton OnClicked 구독. 폰이 없으면 빈 칸만(SlotCount 기본값) 만든다.
 *   NativeDestruct에서 구독 해제.
 * - RefreshBackpack: SlotContainer에 배낭 칸 수, SafePouchContainer에 안전 주머니 칸 수만큼 SyncSlotWidgets로 맞추고
 *   칸마다 SetSlot(구역, 번호, 내용). 새로 만든 칸의 OnSlotClicked → 선택.
 *   선택 칸이 비었거나 범위 밖이 되면 선택을 푼다. 그 뒤 RefreshSelection.
 * - 칸 클릭: 같은 칸이면 선택 해제, 아니면 선택. RefreshSelection.
 * - RefreshSelection: 칸마다 SetSelected. SelectedNameText·SelectedDescriptionText(있으면)에 선택 아이템 DisplayName·Description(없으면 비움).
 *   버튼 보이기(Visible/Collapsed, 2026-11-26 사용자 결정):
 *   - Discard·Move = 선택이 있을 때.
 *   - Use = 선택 아이템이 쓸 수 있는 소모품(IsUsableConsumable)일 때(어느 구역이든, 2026-11-30 사용자 결정).
 * - 퀵슬롯 구역(QuickSlotContainer, 있으면): 키 1·2·3 칸. 소모품을 끌어다 놓아 플레이어가 자유롭게 지정한다(소모품만 들어간다, MoveSlot이 막는다).
 * - DiscardButton: 선택 칸 DiscardSlot(즉시 파기, 바닥에 떨어뜨리지 않는다). 선택을 푼다.
 * - 끌기: 칸끼리는 UInventorySlotWdgt가 MoveSlot, 지도 쪽 버리기 구역(UInventoryDiscardZoneWdgt)에 놓으면 DiscardSlot.
 *   둘 다 OnInventoryChanged로 이 화면이 다시 채워진다.
 * - MoveButton: 선택 칸을 반대 구역으로 MoveSlot(배낭 ↔ 안전 주머니, 퀵슬롯이면 배낭으로. 반대 구역의 첫 빈 칸, 없으면 0번 칸과 맞바꿈).
 *   선택을 옮긴 칸으로.
 * - UseButton: 선택 칸 UseSlot.
 * - PlaceholderText는 쓰지 않는다(있으면 Collapsed).
 */
UCLASS(Abstract)
class RA_API UBackpackWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void RefreshBackpack();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ---- 위젯 트리 (WBP_Backpack에서 같은 이름으로 만든다) ----

	/** 배낭 칸을 담는 패널 (UniformGridPanel·WrapBox 등 아무 패널) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotContainer;

	/** 안전 주머니 칸을 담는 패널 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SafePouchContainer;

	/** 퀵슬롯 칸(키 1·2·3)을 담는 패널. 칸 위젯의 KeyText에 번호가 나온다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> QuickSlotContainer;

	/** M1 안내 문구 (M2-5부터 숨긴다) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlaceholderText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedDescriptionText;

	/** [버리기] 선택 칸 즉시 파기 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DiscardButton;

	/** [주머니로/배낭으로] 선택 칸을 반대 구역으로 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MoveButton;

	/** [사용] 선택 칸 사용 (퀵슬롯이 없는 소비템만) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> UseButton;

	// ---- 설정 ----

	/** 칸 하나의 위젯 (WBP_Inventory_Slot). 비우면 칸을 만들지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Backpack")
	TSubclassOf<UInventorySlotWdgt> SlotWidgetClass;

	/** 인벤토리를 찾지 못했을 때(에디터 미리보기 등) 만들 빈 칸 수 */
	UPROPERTY(EditDefaultsOnly, Category = "Backpack", meta = (ClampMin = "0"))
	int32 BackpackSlotCount = 6;

	UPROPERTY(EditDefaultsOnly, Category = "Backpack", meta = (ClampMin = "0"))
	int32 SafePouchSlotCount = 1;

private:
	/**
	 * Container의 칸 위젯 수를 Count에 맞춘다. 모자라면 SlotWidgetClass로 만들어 Container와 InOutSlots에 더하고
	 * (클릭 델리게이트 구독), 남으면 뒤에서부터 Container에서 빼고 InOutSlots에서 지운다. Container가 없으면 아무것도 하지 않는다.
	 */
	void SyncSlotWidgets(UPanelWidget* Container, int32 Count, TArray<TObjectPtr<UInventorySlotWdgt>>& InOutSlots);

	UFUNCTION()
	void HandleInventoryChanged();

	void HandleSlotClicked(UInventorySlotWdgt* SlotWidget);
	void RefreshSelection();

	UFUNCTION()
	void HandleDiscardClicked();

	UFUNCTION()
	void HandleMoveClicked();

	UFUNCTION()
	void HandleUseClicked();

	TWeakObjectPtr<UInventoryComp> InventoryComp;

	bool bHasSelection = false;
	EInventorySection SelectedSection = EInventorySection::Backpack;
	int32 SelectedIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> BackpackSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> SafePouchSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> QuickSlotWidgets;
};
