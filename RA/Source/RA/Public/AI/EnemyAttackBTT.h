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
 *   ASC->TryActivateAbilitiesByTag(AbilityTag 하나짜리 컨테이너)가 실패하면(쿨다운·차단 태그) Failed.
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
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
	virtual uint16 GetInstanceMemorySize() const override;

protected:
	/** 활성화할 어빌리티의 태그 (기본 Ability.EnemyAttack. 한 적이 공격을 여러 개 가지면 하위 태그로 나눈다) */
	UPROPERTY(EditAnywhere, Category = "Attack")
	FGameplayTag AbilityTag;
};
