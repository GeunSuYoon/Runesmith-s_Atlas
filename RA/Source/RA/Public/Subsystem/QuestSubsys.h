#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/QuestDefinitionDA.h"
#include "QuestSubsys.generated.h"

class UDungeonDefinitionDA;
class UWorld;
struct FDungeonMapRecord;
struct FExpeditionReport;

DECLARE_LOG_CATEGORY_EXTERN(LogQuest, Log, All);

/**
 * 길드 의뢰 진행 (M3-1, README 7.3). 게임 인스턴스 서브시스템. 완료 기록은 FTownState::CompletedQuests(저장된다).
 * 의뢰 정의는 에셋 타입 Quest(UQuestDefinitionDA)이고 수락 단계 없이 선행 의뢰를 끝내면 진행 중이다.
 *
 * 흐름
 * - 던전: 진행 표시(UQuestTrackerWdgt)가 GetQuestsForDungeon + GetConditionStates(월드)로 조건을 보여 준다.
 * - 무사 귀환: UExpeditionSubsys::FinishExpedition이 CompleteQuestsOnReturn(월드, 이번 지도 기록, 결과)을 부른다.
 *   조건을 채운 의뢰를 완료하고 보상을 준다. 의뢰 완료금은 지도 기록에 남아 지도를 팔 때 받는다(GetQuestRewardGold).
 * - 거점: 출정 게시판(UTownQuestBoardWdgt)이 GetVisibleQuests로 목록과 완료 여부를 보여 준다. 결과창 뒤 완료 화면은 ARAPC가 띄운다.
 */
UCLASS()
class RA_API UQuestSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** UExpeditionSubsys·UTownSubsys를 먼저 초기화한다 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsQuestCompleted(FPrimaryAssetId QuestId) const;

	/** 선행 의뢰를 모두 끝냈는가 (완료 여부와 무관) */
	UFUNCTION(BlueprintPure, Category = "Quest")
	bool ArePrerequisitesMet(const UQuestDefinitionDA* Quest) const;

	/** 진행 중 = 선행 의뢰를 끝냈고 아직 완료하지 않음 */
	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsQuestActive(const UQuestDefinitionDA* Quest) const;

	/** 게시판에 보일 의뢰: 선행 의뢰를 끝낸 것(완료한 것 포함), 정렬 순서대로 */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	TArray<UQuestDefinitionDA*> GetVisibleQuests() const;

	/** 그 던전의 진행 중인 의뢰 (Dungeon이 같은 것) */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	TArray<UQuestDefinitionDA*> GetActiveQuestsForDungeon(const UDungeonDefinitionDA* Dungeon) const;

	/**
	 * 조건 줄마다 지금 상태. RequiredMarks는 같은 행끼리 한 줄(필요 수 = 적은 횟수), RequiredKills는 같은 클래스끼리 한 줄.
	 * World의 UDungeonSubsys(GetSurveyedMarkRowNames)·UEnemyEncounterSubsys(GetRunKillCount)로 센다. World가 없거나 던전이 없으면 현재 0.
	 * 표식 이름 = Quest->Dungeon MarkTable 행의 DisplayName(없으면 행 이름), 적 이름 = 클래스 기본 객체 GetEnemyDisplayName.
	 */
	TArray<FQuestConditionState> GetConditionStates(const UQuestDefinitionDA* Quest, const UWorld* World) const;

	/** GetConditionStates가 모두 IsDone인가 (조건이 하나도 없으면 true) */
	bool AreConditionsMet(const UQuestDefinitionDA* Quest, const UWorld* World) const;

	/**
	 * 무사 귀환 때 의뢰 완료 (UExpeditionSubsys::FinishExpedition이 SettleReturn 뒤에 부른다).
	 * World의 던전 정의로 GetActiveQuestsForDungeon → AreConditionsMet인 의뢰마다:
	 * TownState.CompletedQuests·InOutRecord.CompletedQuests에 더하고, RewardItems를 UTownSubsys::AddTownItems(반환값을
	 * InOutReport.UnlockedRecipeCount에 더함), RewardRunes를 UTownSubsys::UnlockRune, InOutReport.CompletedQuests·QuestRewardItems(합침)·
	 * QuestRewardGold·QuestRewardRunes를 채운다. 완료한 의뢰 수를 돌려준다. OnTownStateChanged는 부르는 쪽이 보낸다.
	 */
	int32 CompleteQuestsOnReturn(const UWorld* World, FDungeonMapRecord& InOutRecord, FExpeditionReport& InOutReport);

	/** 지도 기록의 의뢰 완료금 = CompletedQuests 각 RewardGold 합 (UExpeditionSubsys::GetQuestReward가 부른다) */
	static int32 GetQuestRewardGold(const FDungeonMapRecord& Record);

	/** 완료 화면을 띄울 의뢰 (CompletionTitle이 있는 것) 중 첫 번째. 없으면 nullptr */
	static UQuestDefinitionDA* FindCompletionQuest(const TArray<FPrimaryAssetId>& QuestIds);
};
