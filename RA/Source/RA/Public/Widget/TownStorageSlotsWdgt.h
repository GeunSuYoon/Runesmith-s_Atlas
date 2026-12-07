#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widget/TownItemGridWdgt.h"
#include "TownStorageSlotsWdgt.generated.h"

class UButton;
class UInventorySlotWdgt;
class UItemDefinitionDA;
class UPanelWidget;
class UTextBlock;

/**
 * 창고 보관함을 탐사 배낭과 같은 칸(UInventorySlotWdgt)으로 보여 준다 (WBP_Town_StorageSlots, M3-4 사용자 결정:
 * 거점 창고·인벤토리 UI를 탐사 배낭 UI와 통일). 창고 [아이템] 탭 왼쪽에 두고, 오른쪽에는 WBP_Backpack(폰 인벤토리 = 거점 인벤토리)을 둔다.
 *
 * 동작 계약
 * - 분류 탭: CategoryTabContainer(선택)에 CategoryTabs 버튼(UTownItemGridWdgt::AddTabButton, 글자 CategoryTabFontSize). 첫 탭 선택,
 *   고른 탭 버튼은 비활성. 고른 탭 분류(비면 전체)만 보인다.
 * - 칸: SlotContainer에 보관함(UTownSubsys::GetTownItems) 줄마다 SlotWidgetClass 칸 하나(SetStorageSlot), 모자라면 MinSlotCount까지 빈 칸. 칸은 다시 쓴다.
 * - 칸 클릭 = 선택(빈 칸이면 해제) → SelectedPanel(선택) 보이기, SelectedNameText·SelectedDescriptionText,
 *   SelectedInfoText(SelectedInfoFormat: {Count} 보관 수, {Price} 판매가), MoveToInventoryButton(소비 분류일 때만 보임, CanUseTown일 때만 누름)
 *   → UTownSubsys::MoveStorageToCarried(Id, MaxStack, Backpack, INDEX_NONE).
 * - 끌어 놓기: 칸을 배낭 칸에 놓으면 UInventorySlotWdgt가 MoveStorageToCarried. 배낭 칸을 이 위젯(칸이나 빈 곳)에 놓으면 MoveCarriedToStorage.
 * - 갱신은 UExpeditionSubsys::OnTownStateChanged에서만.
 * 문구·배치는 WBP와 이 클래스의 EditAnywhere 기본값.
 */
UCLASS(Abstract)
class RA_API UTownStorageSlotsWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UTownStorageSlotsWdgt(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UFUNCTION()
	void Refresh();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> CategoryTabContainer;

	/** 선택한 아이템 정보 묶음. 선택이 없으면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedInfoText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MoveToInventoryButton;

	/** 고른 탭에 보일 아이템이 없을 때 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyNotice;

	UPROPERTY(EditAnywhere, Category = "Storage")
	TSubclassOf<UInventorySlotWdgt> SlotWidgetClass;

	UPROPERTY(EditAnywhere, Category = "Storage")
	TArray<FTownItemCategoryTab> CategoryTabs;

	UPROPERTY(EditAnywhere, Category = "Storage", meta = (ClampMin = "6"))
	int32 CategoryTabFontSize = 12;

	UPROPERTY(EditAnywhere, Category = "Storage")
	FMargin CategoryTabPadding = FMargin(8.f, 1.f);

	/** 보관함 줄이 이보다 적으면 빈 칸으로 채운다 (배낭처럼 칸 모양을 보이게) */
	UPROPERTY(EditAnywhere, Category = "Storage", meta = (ClampMin = "0"))
	int32 MinSlotCount = 12;

	UPROPERTY(EditAnywhere, Category = "Storage|Text")
	FText SelectedInfoFormat = NSLOCTEXT("Town", "StorageSlotInfo", "보관 {Count}개 · 판매가 {Price}G");

private:
	void BuildCategoryTabs();
	void UpdateTabButtons();
	bool PassesTab(const UItemDefinitionDA* Definition) const;
	void RefreshSelection();
	void HandleSlotClicked(UInventorySlotWdgt* ClickedSlot);

	UFUNCTION()
	void HandleTabClicked();

	UFUNCTION()
	void HandleMoveClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> SlotWidgets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> TabButtons;

	int32 SelectedTab = 0;
	bool bTabsBuilt = false;
	FPrimaryAssetId SelectedItem;
};
