#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GameplayTagContainer.h"
#include "EnemyAttackBTT.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;

/**
 * 적 공격 태스크 (M2-4, 본문 T015). 폰 ASC에서 AbilityTag를 가진 어빌리티(UEnemyAttackGA 계열 BP)를 활성화하고 끝날 때까지 기다린다.
 *
 * 동작 계약
 * - ExecuteTask: 폰 ASC가 없거나 AEnemyChar::CanAct()가 false면 Failed.
 *   AbilityTag 어빌리티 중 하나를 고른다(M3-1 패턴 선택: 활성화 가능 + 목표 거리가 UEnemyAttackGA 패턴 거리 안, PatternWeight 비중).
 *   고를 것이 없거나 활성화가 실패하면(쿨다운 등):
 *   bWaitUntilReady면 InProgress로 남아 매 틱 다시 시도한다(쿨다운 동안 제자리 대기. 다가가기 가지로 넘어가지 않는다).
 *   대기 중 CanAct가 false거나 WaitWhileKey(기본 InAttackRange, Bool)가 false가 되면 Failed. bWaitUntilReady가 꺼져 있으면 바로 Failed.
 *   성공하면 ASC->OnAbilityEnded를 구독하고 InProgress. 활성화된 어빌리티의 AbilityTags에 AbilityTag가 있으면 그 종료를 기다린다.
 * - 어빌리티가 끝나면: 취소(bWasCancelled)면 Failed, 아니면 Succeeded로 FinishLatentTask.
 * - AbortTask: AbilityTag 어빌리티를 취소(CancelAbilities)하고 Aborted.
 * - OnTaskFinished: 구독 해제. 노드 메모리(FEnemyAttackBTTMemory)에 구독 핸들을 둔다(InstancePerController 아님).
 */
UCLASS()
class RA_API UEnemyAttackBTT : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UEnemyAttackBTT();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
	virtual uint16 GetInstanceMemorySize() const override;

protected:
	/** 활성화할 어빌리티의 태그 (기본 Ability.EnemyAttack. 한 적이 공격을 여러 개 가지면 하위 태그로 나눈다) */
	UPROPERTY(EditAnywhere, Category = "Attack")
	FGameplayTag AbilityTag;

	/** 켜면 바로 활성화할 수 없을 때(쿨다운) 제자리에서 기다렸다가 공격한다 */
	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bWaitUntilReady = true;

	/** 기다리는 동안 이 Bool 키가 false가 되면 실패한다(사거리를 벗어남) */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (EditCondition = "bWaitUntilReady"))
	FBlackboardKeySelector WaitWhileKey;

private:
	/** 활성화를 시도한다. 시작 못 하면 Failed, 진행 중이면 InProgress(종료 구독), 바로 끝났으면 그 결과 */
	EBTNodeResult::Type TryStartAttack(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory);
};
