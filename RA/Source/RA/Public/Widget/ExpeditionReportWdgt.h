#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/ExpeditionData.h"
#include "ExpeditionReportWdgt.generated.h"

class UButton;
class UPanelWidget;
class UTextBlock;
class UTownItemEntryWdgt;
class UWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnExpeditionReportCloseRequested, class UExpeditionReportWdgt*);

/**
 * 정산 결과창 (M2-6, WBP_Town_Report). 거점에 도착했을 때 ARAPC::OpenReportScreen이 한 번 띄운다.
 * 무사 귀환과 구출 사망을 같은 화면에서 보여 준다. 라벨·안내 문구는 WBP에 적고 C++는 값과 보이기만 정한다.
 *
 * 동작 계약 (본문 T031)
 * - ShowReport(결과):
 *   · SurvivedPanel은 bSurvived일 때만, RescuedPanel은 !bSurvived일 때만 보인다(제목·안내 문구는 각 패널 안 WBP 글자).
 *   · RecoveredList: RecoveredItems 한 줄마다 ItemEntryClass(UTownItemEntryWdgt) 하나 —
 *     SetEntry(번호, 묶음, UItemDefinitionDA::Resolve(ItemId), 가격 0), SetAction(빈 글자, false). 비면 RecoveredEmptyNotice를 보인다.
 *   · LostSection은 LostItems가 있을 때만 보이고 LostList를 같은 방식으로 채운다.
 *   · RecipeUnlockText: UnlockedRecipeCount > 0이면 RecipeUnlockFormat({Count})으로 채우고 보인다, 아니면 숨긴다.
 *   · RuneSection은 RuneUnlocks가 있을 때만 보인다. RuneProgressText = 룬마다 한 줄
 *     (bUnlocked면 RuneUnlockedLineFormat, 아니면 RuneProgressLineFormat; {Rune} = URuneDefinitionDA 표시 이름(에셋 매니저로 동기 로드, 없으면 에셋 이름),
 *      {Before}·{After} = 백분율 정수(FloorToInt(값 × 100))), 줄은 줄바꿈으로 잇는다.
 *   · MapLostNotice는 bMapLost일 때만 보인다.
 *   · EquipmentLossSection은 LostWeapon 또는 LostArmor가 유효할 때만 보인다. EquipmentLossText = 잃은 것마다 한 줄 EquipmentLostLineFormat
 *     ({Name} = 무기/방어구 정의 DisplayName(없으면 ID 이름), {Grade} = UEquipmentDS::FindGrade 표시 이름). 무기의 PermanentRunes 중 유효한 룬이
 *     있으면 RunesLostLineFormat({Count}) 줄을 더한다. 아무것도 잃지 않은 사망이면 NoEquipmentLostNotice를 보인다(!bSurvived일 때만).
 *   · RescueWeaponNotice는 bRescueWeaponGranted일 때만 보인다.
 *   · 의뢰 (M3-1, 본문 T034): QuestSection은 CompletedQuests가 있을 때만 보인다. QuestText = 의뢰마다 QuestCompletedLineFormat({Quest} = 의뢰
 *     GetDisplayNameSafe) 줄 + QuestRewardGold > 0이면 QuestGoldLineFormat({Gold}) 줄 + QuestRewardRunes마다 QuestRuneLineFormat({Rune}) 줄.
 *     QuestRewardList는 QuestRewardItems를 RecoveredList와 같은 방식으로 채운다(비면 숨김).
 *   · 바인딩이 없는 위젯은 건너뛴다(모두 선택). 항목 위젯은 다시 쓰고 남는 것은 숨긴다.
 * - NativeConstruct: CloseButton → RequestClose.
 * - RequestClose: OnCloseRequested(this) — ARAPC가 받아 내리고 ClearLastReport한다.
 */
UCLASS(Abstract)
class RA_API UExpeditionReportWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Report")
	void ShowReport(const FExpeditionReport& Report);

	UFUNCTION(BlueprintCallable, Category = "Report")
	void RequestClose();

	FOnExpeditionReportCloseRequested OnCloseRequested;

protected:
	virtual void NativeConstruct() override;

	/** 결과를 채운 뒤 BP 연출용 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Report")
	void OnReportShown(bool bSurvived);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SurvivedPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RescuedPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> RecoveredList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RecoveredEmptyNotice;

	/** 인벤토리에 남긴 소모품 구역·목록 (M3-4, KeptItems가 비면 구역을 숨긴다) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> KeptSection;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> KeptList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LostSection;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> LostList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RecipeUnlockText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RuneSection;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RuneProgressText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MapLostNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EquipmentLossSection;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EquipmentLossText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NoEquipmentLostNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RescueWeaponNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuestSection;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> QuestRewardList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	/** 아이템 한 줄 (WBP_Town_ItemEntry 재사용) */
	UPROPERTY(EditAnywhere, Category = "Report")
	TSubclassOf<UTownItemEntryWdgt> ItemEntryClass;

	/** {Count} */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText RecipeUnlockFormat = NSLOCTEXT("Report", "RecipeUnlock", "제작서로 제작식 {Count}개 해금");

	/** {Rune} {Before} {After} */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText RuneProgressLineFormat = NSLOCTEXT("Report", "RuneProgress", "{Rune} 제작법 {Before}% → {After}%");

	/** {Rune} */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText RuneUnlockedLineFormat = NSLOCTEXT("Report", "RuneUnlocked", "{Rune} 제작법 해금! 대장간에서 만들 수 있다");

	/** {Name} {Grade} */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText EquipmentLostLineFormat = NSLOCTEXT("Report", "EquipmentLost", "{Name} ({Grade}) — 구출 사례금으로 잃음");

	/** {Count} */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText RunesLostLineFormat = NSLOCTEXT("Report", "RunesLost", "무기에 낀 영구 룬 {Count}개도 함께 잃음");

	/** {Quest} (M3-1) */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText QuestCompletedLineFormat = NSLOCTEXT("Report", "QuestCompleted", "의뢰 완료: {Quest}");

	/** {Gold} (M3-1) */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText QuestGoldLineFormat = NSLOCTEXT("Report", "QuestGold", "의뢰 완료금 {Gold}G 받음");

	/** {Rune} (M3-1) */
	UPROPERTY(EditDefaultsOnly, Category = "Report|Text")
	FText QuestRuneLineFormat = NSLOCTEXT("Report", "QuestRune", "{Rune} 룬 제작법 해금 (의뢰 보상)");

private:
	UFUNCTION()
	void HandleCloseClicked();

	/** List에 Items만큼 ItemEntryClass 항목을 맞춰 채운다(다시 쓰기, 남는 항목 숨김) */
	void FillItemList(UPanelWidget* List, const TArray<FItemStack>& Items);
};
