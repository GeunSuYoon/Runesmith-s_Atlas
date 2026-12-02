#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Data/TutorialDefinitionDA.h"
#include "TutorialSubsys.generated.h"

class APawn;
class UAbilitySystemComponent;
struct FGameplayEventData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialFinished, bool, bSkipped);

/**
 * 훈련장 튜토리얼 진행 (M3-2, 본문 T037). 거점 월드에서만 쓰고, 끝냈는지는 FTownState::bTutorialCompleted(저장)에 남긴다.
 *
 * 동작 계약
 * - StartTutorial(정의, 폰): 정의·폰이 없거나 단계가 0개거나 이미 진행 중이면 false. 단계 0부터 시작(StartStep).
 *   폰 ASC에 정의의 모든 단계 CompleteEvent 중 Tutorial.*이 아닌 태그로 GameplayEvent 구독(AddGameplayEventTagContainerDelegate) → HandleGameplayEvent.
 * - StartStep(i): 진행 수 0, 단계 GrantItems를 폰 UInventoryComp::AddItem, OnTutorialChanged.
 * - NotifyTutorialEvent(태그): 진행 중이고 태그가 지금 단계 CompleteEvent와 정확히 같으면 진행 수 +1. RequiredCount에 닿으면 다음 단계,
 *   마지막 단계였으면 FinishTutorial(false). 그 밖에는 무시. HandleGameplayEvent도 같은 함수를 부른다.
 * - SkipTutorial: 진행 중이면 FinishTutorial(true).
 * - FinishTutorial(bSkipped): ASC 구독 해제, 진행 끝, UExpeditionSubsys::GetMutableTownState().bTutorialCompleted = true → NotifyTownStateChanged(저장),
 *   OnTutorialChanged, OnTutorialFinished(bSkipped). 단계 GrantItems로 준 아이템은 회수하지 않는다(거점 배낭은 저장되지 않는다).
 * - Deinitialize·폰이 사라지면 구독을 해제한다(완료로 치지 않는다 — 다음에 거점에 오면 다시 시작).
 * - IsTutorialCompleted(월드 컨텍스트): UExpeditionSubsys의 FTownState::bTutorialCompleted.
 * - 로그 LogTutorial: 시작·단계 변경·끝(건너뜀 여부).
 */
UCLASS()
class RA_API UTutorialSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	bool StartTutorial(UTutorialDefinitionDA* Definition, APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void NotifyTutorialEvent(FGameplayTag EventTag);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void SkipTutorial();

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsTutorialActive() const { return ActiveDefinition != nullptr; }

	/** 지금 단계 번호(0부터). 진행 중이 아니면 INDEX_NONE */
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	int32 GetCurrentStepIndex() const { return IsTutorialActive() ? StepIndex : INDEX_NONE; }

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	int32 GetNumSteps() const;

	/** 지금 단계. 진행 중이 아니면 false */
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool GetCurrentStep(FTutorialStep& OutStep) const;

	/** 지금 단계의 진행 수 (0 ~ RequiredCount) */
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	int32 GetCurrentProgress() const { return StepProgress; }

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	UTutorialDefinitionDA* GetActiveDefinition() const { return ActiveDefinition; }

	/** 끝냈는지(저장된 거점 상태) */
	static bool IsTutorialCompleted(const UObject* WorldContext);

	/** 단계·진행 수가 바뀔 때, 시작·끝날 때 */
	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTutorialChanged OnTutorialChanged;

	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTutorialFinished OnTutorialFinished;

	virtual void Deinitialize() override;

private:
	void StartStep(int32 NewIndex);
	void FinishTutorial(bool bSkipped);
	void HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload);
	void UnbindPawnEvents();

	UPROPERTY(Transient)
	TObjectPtr<UTutorialDefinitionDA> ActiveDefinition;

	TWeakObjectPtr<APawn> TutorialPawn;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	FDelegateHandle GameplayEventHandle;
	FGameplayTagContainer BoundEventTags;
	int32 StepIndex = 0;
	int32 StepProgress = 0;
};
