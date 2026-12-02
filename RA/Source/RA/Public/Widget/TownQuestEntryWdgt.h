#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownQuestEntryWdgt.generated.h"

class UQuestDefinitionDA;
class UTextBlock;
class UWidget;

/**
 * 의뢰 한 줄 (M3-1, WBP_Town_QuestEntry, 본문 T034). 엔트리 공통 틀(EntryRoot → Divider + EntryCard)을 따른다.
 *
 * 동작 계약
 * - SetQuest(의뢰, 완료):
 *   · NameText = 의뢰 GetDisplayNameSafe, DescriptionText = Description(비면 숨김).
 *   · ConditionText = UQuestSubsys::GetConditionStates(의뢰, nullptr) 줄마다 (Kind == Mark면 MarkConditionFormat, Kill이면 KillConditionFormat;
 *     {Label} {Required}), 마지막 줄 ReturnConditionText. 줄은 줄바꿈으로 잇는다.
 *   · RewardText = RewardDescription이 있으면 그것. 없으면 줄마다: RewardGold > 0이면 RewardGoldFormat({Gold}),
 *     RewardItems마다 RewardItemFormat({Item} = UItemDefinitionDA::Resolve 표시 이름(없으면 ID 이름), {Count}),
 *     RewardRunes마다 RewardRuneFormat({Rune} = 룬 정의 표시 이름(에셋 매니저로 동기 로드, 없으면 ID 이름)).
 *   · CompletedMark는 완료일 때만, ActiveMark는 아닐 때만 보인다(문구는 WBP).
 * - 바인딩은 모두 선택. 없는 위젯은 건너뛴다.
 */
UCLASS(Abstract)
class RA_API UTownQuestEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void SetQuest(UQuestDefinitionDA* Quest, bool bCompleted);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ConditionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RewardText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CompletedMark;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ActiveMark;

	/** {Label} {Required} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText MarkConditionFormat = NSLOCTEXT("Quest", "BoardMark", "· {Label} 기록 ({Required}개)");

	/** {Label} {Required} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText KillConditionFormat = NSLOCTEXT("Quest", "BoardKill", "· {Label} 처치");

	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText ReturnConditionText = NSLOCTEXT("Quest", "BoardReturn", "· 위 조건을 채우고 살아서 귀환");

	/** {Gold} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText RewardGoldFormat = NSLOCTEXT("Quest", "BoardRewardGold", "의뢰 완료금 {Gold}G (지도 판매가에 포함)");

	/** {Item} {Count} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText RewardItemFormat = NSLOCTEXT("Quest", "BoardRewardItem", "{Item} ×{Count}");

	/** {Rune} */
	UPROPERTY(EditDefaultsOnly, Category = "Quest|Text")
	FText RewardRuneFormat = NSLOCTEXT("Quest", "BoardRewardRune", "{Rune} 룬 제작법 해금");
};
