#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownStorageRuneWdgt.generated.h"

class UPanelWidget;
class URuneSocketSlotWdgt;
class UTextBlock;
class UWidget;

/**
 * 창고 [룬] 탭 (M2-3, WBP_Town_StorageRune, 본문 T027). 보기 전용.
 * - OwnedRuneList ← FTownState::OwnedRunes(무기에 끼지 않은 영구 룬)마다 SlotClass 칸 SetSocket(i, Owned, 룬), 클릭 불가.
 *   EmptyOwnedNotice는 보유 룬이 없을 때만 보인다. OwnedCountValue = 보유 수.
 * - UnlockedRuneList ← FTownState::UnlockedRunes마다 SlotClass 칸 SetSocket(i, Owned, 룬), 클릭 불가 (대장간에서 만들 수 있는 룬).
 * - 끼우기·빼기는 [무기] 탭(UTownEquipWdgt)에서 한다. 해금률 표시는 M2-6.
 * - NativeConstruct: OnTownStateChanged 구독 → Refresh. 칸 위젯은 수가 바뀔 때만 만들거나 지운다. 룬 정의는 PrimaryAssetId → 동기 로드.
 */
UCLASS(Abstract)
class RA_API UTownStorageRuneWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> OwnedRuneList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OwnedCountValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyOwnedNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> UnlockedRuneList;

	/** 룬 칸 (WBP_Rune_SocketSlot) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<URuneSocketSlotWdgt> SlotClass;

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> OwnedSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> UnlockedSlots;
};
