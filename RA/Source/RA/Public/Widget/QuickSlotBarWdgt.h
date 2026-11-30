#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuickSlotBarWdgt.generated.h"

class APawn;
class UInventoryComp;
class UInventorySlotWdgt;
class UPanelWidget;

/**
 * 기본 HUD의 퀵슬롯 바 (2026-11-30 사용자 결정: 키 1·2·3에 무엇이 지정됐는지 화면 오른쪽 아래에 늘 보인다).
 * ARAPC가 BeginPlay에서 QuickSlotBarClass(WBP_HUD_QuickSlotBar)로 만들어 뷰포트에 올리고, 폰이 바뀔 때 BindInventory를 부른다.
 * 위치·크기는 WBP(오른쪽 아래 앵커). 마우스를 받지 않는다(지정은 Tab 배낭 화면에서 끌어다 놓는다).
 *
 * 동작 계약
 * - BindInventory(인벤토리): 이전 인벤토리 OnInventoryChanged 구독을 풀고 새 인벤토리를 구독한 뒤 Refresh.
 * - Refresh: SlotContainer의 칸 위젯을 인벤토리 GetQuickSlotCount만큼 SlotWidgetClass로 맞추고(끌기 끔)
 *   칸마다 SetSlot(QuickSlot, 번호, 내용). 칸 위젯의 KeyText에 1·2·3이 나온다.
 * - NativeConstruct: HitTestInvisible. NativeDestruct: 구독 해제.
 * 매 프레임 갱신하지 않는다.
 */
UCLASS(Abstract)
class RA_API UQuickSlotBarWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindInventory(UInventoryComp* Inventory);

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 퀵슬롯 칸을 담는 패널 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotContainer;

	/** 칸 하나의 위젯 (WBP_Inventory_Slot) */
	UPROPERTY(EditDefaultsOnly, Category = "QuickSlot")
	TSubclassOf<UInventorySlotWdgt> SlotWidgetClass;

private:
	UFUNCTION()
	void HandleInventoryChanged();

	TWeakObjectPtr<UInventoryComp> InventoryComp;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventorySlotWdgt>> SlotWidgets;
};
