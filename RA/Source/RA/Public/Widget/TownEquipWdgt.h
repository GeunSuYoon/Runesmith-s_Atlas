#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownEquipWdgt.generated.h"

class UPanelWidget;
class UTextBlock;
class UWidget;
class URuneSocketSlotWdgt;
class UTownEquipEntryWdgt;

/**
 * 거점 장착 화면 (M2-2, WBP_Town_Equip, 본문 T024). WBP_Town_Screen 위젯 트리 안에 둔다.
 * 무기·방어구 장착과 무기의 영구 룬 끼우기·빼기. 판매·제작은 M2-3 보관함·대장간.
 * 라벨("무기", "방어구", "영구 소켓", "보유 룬")은 WBP에 적고 C++는 목록과 값만 채운다.
 *
 * 동작 계약
 * - NativeConstruct: UExpeditionSubsys::OnTownStateChanged 구독 → Refresh. SelectedWeaponId가 무효면 장착 무기를 고른다.
 * - Refresh (항목 위젯은 수가 바뀔 때만 만들거나 지운다):
 *   WeaponList ← 보유 무기마다 EntryClass 항목 SetWeapon(무기, 장착 중, 선택됨), OnEntrySelected → HandleWeaponSelected.
 *   ArmorList ← 맨 앞 "방어구 없음"(무효 FArmorInstance) + 보유 방어구마다 SetArmor(방어구, 장착 중).
 *   SelectedWeaponValue = 선택 무기 이름.
 *   SocketContainer ← 선택 무기의 영구 소켓 PermanentSlots칸(UEquipmentDS::FindGrade): 룬이 있으면 SetSocket(i, Permanent, 룬), 없으면 Empty.
 *     모두 클릭 가능, SelectedSocketIndex 칸만 SetSelected(true). OnSocketClicked → HandleSocketClicked.
 *   OwnedRuneList ← TownState.OwnedRunes마다 SetSocket(i, Owned, 룬), 클릭 가능, OnSocketClicked → HandleOwnedRuneClicked.
 *   EmptyRunesNotice는 보유 룬이 없을 때만 보인다.
 *   출정 중·정산 대기 중이면 모든 버튼·칸을 비활성(장비는 거점에서만 바꾼다; 서브시스템도 거절한다).
 * - HandleSocketClicked(i): 그 칸에 룬이 있으면 SetWeaponRune(선택 무기, i, 무효) = 빼기. 비어 있으면 SelectedSocketIndex = i 후 Refresh.
 * - HandleOwnedRuneClicked(i): 칸 = SelectedSocketIndex가 유효하고 비어 있으면 그 칸, 아니면 첫 빈 영구 칸. 없으면 무시.
 *   SetWeaponRune(선택 무기, 칸, OwnedRunes[i]).
 * - 룬 정의는 에셋 매니저 PrimaryAssetId → 동기 로드로 찾는다.
 * - M2-3: 모든 위젯이 선택(BindWidgetOptional)이다. 창고 [무기] 탭은 WeaponList·SocketContainer·OwnedRuneList, [방어구] 탭은 ArmorList만 있는
 *   다른 WBP(같은 부모)로 쓴다. 없는 패널은 건너뛴다.
 */
UCLASS(abstract)
class RA_API UTownEquipWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> WeaponList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> ArmorList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedWeaponValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SocketContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> OwnedRuneList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyRunesNotice;

	/** 무기·방어구 항목 (WBP_Town_EquipEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownEquipEntryWdgt> EntryClass;

	/** 소켓·보유 룬 칸 (WBP_Rune_SocketSlot) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<URuneSocketSlotWdgt> SocketSlotClass;

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleWeaponSelected(FGuid WeaponId);

	UFUNCTION()
	void HandleSocketClicked(int32 SlotIndex);

	UFUNCTION()
	void HandleOwnedRuneClicked(int32 RuneIndex);

	FGuid SelectedWeaponId;
	int32 SelectedSocketIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownEquipEntryWdgt>> WeaponEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownEquipEntryWdgt>> ArmorEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> SocketSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> OwnedRuneSlots;
};
