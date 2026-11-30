#pragma once

#include "CoreMinimal.h"
#include "Widget/TownFacilityWdgt.h"
#include "TownStorageWdgt.generated.h"

class UButton;
class UWidgetSwitcher;

/**
 * 창고 화면 (M2-3, WBP_Town_Storage, 본문 T027). README 6.1 거점 보관함 5탭 [무기][방어구][룬][재료·부산물][지도].
 * 탭 내용은 WBP에서 TabSwitcher의 자식으로 미리 놓는다(각자 OnTownStateChanged로 스스로 갱신하는 위젯):
 *   0 무기 = WBP_Town_Equip(UTownEquipWdgt: 무기 목록·장착·영구 소켓·보유 룬 끼우기)
 *   1 방어구 = WBP_Town_EquipArmor(UTownEquipWdgt, ArmorList만 있는 트리)
 *   2 룬 = WBP_Town_StorageRune(UTownStorageRuneWdgt)
 *   3 재료·부산물 = WBP_Town_ItemGrid(UTownItemGridWdgt, 보기 전용)
 *   4 지도 = WBP_Town_StoredMapList(UTownStoredMapListWdgt: 보관 지도 판매·이 지도로 출정)
 * 판매는 상점에서 한다(지도만 지도 탭에서 바로 판다 — M1-4와 같다).
 *
 * 동작 계약
 * - NativeConstruct: 탭 버튼 5개(있는 것만) OnClicked → SelectTab(0~4). 처음 탭 = InitialTab.
 * - SelectTab(i): TabSwitcher->SetActiveWidgetIndex(i)(자식 수 범위 안일 때만), 선택한 탭 버튼만 비활성(눌린 표시)으로.
 * - RefreshFacility: 할 일 없음(탭 위젯이 스스로 갱신한다).
 */
UCLASS(Abstract)
class RA_API UTownStorageWdgt : public UTownFacilityWdgt
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Town|Storage")
	void SelectTab(int32 TabIndex);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> TabSwitcher;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> WeaponTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ArmorTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RuneTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ItemTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MapTabButton;

	UPROPERTY(EditDefaultsOnly, Category = "Town|Storage", meta = (ClampMin = "0", ClampMax = "4"))
	int32 InitialTab = 0;

private:
	UFUNCTION()
	void HandleWeaponTab();

	UFUNCTION()
	void HandleArmorTab();

	UFUNCTION()
	void HandleRuneTab();

	UFUNCTION()
	void HandleItemTab();

	UFUNCTION()
	void HandleMapTab();
};
