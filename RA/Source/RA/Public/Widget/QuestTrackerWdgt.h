#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuestTrackerWdgt.generated.h"

class AEnemyChar;
class UTextBlock;
class UWidget;

/**
 * 던전 HUD의 의뢰 진행 표시 (M3-1, WBP_HUD_QuestTracker, 본문 T034). PC_Player의 HUDWidgetClasses로 늘 떠 있다.
 *
 * 동작 계약
 * - NativeConstruct: 월드의 UDungeonSubsys OnDungeonBuilt·OnFloorChanged·OnMarkSurveyed, UEnemyEncounterSubsys OnEnemyKilled를 구독
 *   (NativeDestruct에서 해제) → Refresh.
 * - Refresh: UQuestSubsys::GetActiveQuestsForDungeon(UDungeonSubsys::GetDefinition()). 없거나 던전이 없으면 TrackerRoot(없으면 자신)를 숨긴다.
 *   있으면 보이고 TrackerText = 의뢰마다 QuestHeaderFormat({Quest}) 줄 + GetConditionStates(의뢰, 월드) 줄마다
 *   (IsDone이면 ConditionDoneFormat, 아니면 ConditionPendingFormat; {Label} {Current} {Required}) + 모두 IsDone이면 ReturnReadyText 줄.
 *   의뢰 사이는 빈 줄.
 * - 마우스를 받지 않는다(HitTestInvisible).
 */
UCLASS(Abstract)
class RA_API UQuestTrackerWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TrackerRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TrackerText;

	/** {Quest} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText QuestHeaderFormat = NSLOCTEXT("Quest", "TrackerHeader", "의뢰: {Quest}");

	/** {Label} {Current} {Required} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText ConditionDoneFormat = NSLOCTEXT("Quest", "TrackerDone", "✔ {Label} {Current}/{Required}");

	/** {Label} {Current} {Required} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText ConditionPendingFormat = NSLOCTEXT("Quest", "TrackerPending", "· {Label} {Current}/{Required}");

	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText ReturnReadyText = NSLOCTEXT("Quest", "TrackerReturn", "→ 살아서 귀환하면 의뢰 완료");

private:
	UFUNCTION()
	void HandleDungeonChanged();

	UFUNCTION()
	void HandleFloorChanged(int32 FloorIndex);

	UFUNCTION()
	void HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName);

	UFUNCTION()
	void HandleEnemyKilled(AEnemyChar* Enemy);
};
