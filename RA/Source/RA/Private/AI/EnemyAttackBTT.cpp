#include "AI/EnemyAttackBTT.h"

#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Enemy/EnemyChar.h"
#include "GAS/RAGameplayTags.h"

namespace
{
	/** 노드 메모리. 어빌리티 종료 구독 핸들 */
	struct FEnemyAttackBTTMemory
	{
		FDelegateHandle AbilityEndedHandle;
		TWeakObjectPtr<UAbilitySystemComponent> ASC;
	};
}

UEnemyAttackBTT::UEnemyAttackBTT()
{
	NodeName = TEXT("Enemy Attack");
	bNotifyTaskFinished = true;
	AbilityTag = RATags::Ability_EnemyAttack;
}

EBTNodeResult::Type UEnemyAttackBTT::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// T015: 헤더 동작 계약
	return EBTNodeResult::Failed;
}

EBTNodeResult::Type UEnemyAttackBTT::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// T015: AbilityTag 어빌리티 취소
	return EBTNodeResult::Aborted;
}

void UEnemyAttackBTT::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	// T015: 구독 해제
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

uint16 UEnemyAttackBTT::GetInstanceMemorySize() const
{
	return sizeof(FEnemyAttackBTTMemory);
}
