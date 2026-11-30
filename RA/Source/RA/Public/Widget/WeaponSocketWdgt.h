#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WeaponSocketWdgt.generated.h"

class UPanelWidget;
class UTextBlock;
class UEquipmentComp;
class URuneCombatComp;
class URuneSocketSlotWdgt;

/**
 * 던전 Tab 화면의 무기 소켓 표시 (M2-2, WBP_Weapon_Sockets, 본문 T024). WBP_Backpack 위젯 트리 안에 둔다.
 * 라벨("무기", "소켓")은 WBP에 적고 C++는 값만 채운다.
 *
 * 동작 계약
 * - NativeConstruct: 소유 플레이어 폰의 UEquipmentComp::OnEquipmentChanged와 URuneCombatComp::OnRuneStacksChanged를 구독하고 Refresh.
 *   NativeDestruct에서 해제. 폰이 없으면(미리보기) 빈 소켓 PreviewSocketCount개.
 * - Refresh:
 *   WeaponNameValue = 장착 무기 정의(ACombatChar::GetEquippedWeapon)의 DisplayName, GradeValue = UEquipmentDS::FindGrade(무기 등급).DisplayName
 *   (글자색 = 등급 Color, 무기 인스턴스가 없으면 GradeValue 숨김).
 *   SocketContainer에 SlotWidgetClass 칸을 [영구 룬(GetBaseRunes) → 임시 룬(GetRunTempRunes) → 빈 칸] 순서로 채운다.
 *   총 칸 수 = UEquipmentComp::GetMaxSockets(), 음수(제한 없음)면 영구 + 임시 수. 칸은 다시 쓴다. 클릭 불가(SetClickable(false)).
 */
UCLASS(abstract)
class RA_API UWeaponSocketWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Weapon Socket")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SocketContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WeaponNameValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GradeValue;

	/** 소켓 칸 위젯 (WBP_Rune_SocketSlot) */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon Socket")
	TSubclassOf<URuneSocketSlotWdgt> SlotWidgetClass;

	/** 폰이 없을 때(디자이너 미리보기) 보여 줄 빈 칸 수 */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon Socket", meta = (ClampMin = "0"))
	int32 PreviewSocketCount = 2;

private:
	UFUNCTION()
	void HandleChanged();

	TWeakObjectPtr<UEquipmentComp> EquipmentComp;
	TWeakObjectPtr<URuneCombatComp> RuneCombatComp;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> SlotWidgets;
};
