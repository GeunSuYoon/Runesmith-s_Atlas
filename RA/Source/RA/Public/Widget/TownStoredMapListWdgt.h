#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownStoredMapListWdgt.generated.h"

class UPanelWidget;
class UTownStoredMapEntryWdgt;
class UWidget;

/**
 * 보관 지도 목록 (M2-3, WBP_Town_StoredMapList, 본문 T027). 창고 [지도] 탭과 출정 화면이 같이 쓴다.
 * UTownScreenWdgt::RefreshStoredMaps와 같은 일을 독립 위젯으로 한다(항목 = 기존 UTownStoredMapEntryWdgt: 판매·이 지도로 출정).
 * - NativeConstruct: OnTownStateChanged 구독 → Refresh.
 * - Refresh: 보관 지도 수만큼 EntryClass 항목을 맞추고(다시 쓴다) SetStoredMap(지도, EvaluateStoredMap, CanDepart).
 *   EmptyNotice는 보관 지도가 없을 때만 보인다. CountValue(있으면) = "n / 최대"가 아니라 숫자 n, MaxValue(있으면) = UExpeditionDS::MaxStoredMaps.
 */
UCLASS(Abstract)
class RA_API UTownStoredMapListWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> EntryContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UTextBlock> CountValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UTextBlock> MaxValue;

	/** 지도 한 장 (WBP_Town_StoredMapEntry) */
	UPROPERTY(EditAnywhere, Category = "Town")
	TSubclassOf<UTownStoredMapEntryWdgt> EntryClass;

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownStoredMapEntryWdgt>> Entries;
};
