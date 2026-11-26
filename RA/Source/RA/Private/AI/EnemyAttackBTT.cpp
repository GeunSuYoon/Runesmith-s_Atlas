#include "AI/EnemyAttackBTT.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Enemy/EnemyChar.h"
#include "GAS/RAGameplayTags.h"

#include <type_traits>

namespace
{
	struct FEnemyAttackBTTMemory
	{
		FDelegateHandle AbilityEndedHandle;
		TWeakObjectPtr<UAbilitySystemComponent> ASC;

		void Unsubscribe()
		{
			if (UAbilitySystemComponent* Component = ASC.Get())
			{
				Component->OnAbilityEnded.Remove(AbilityEndedHandle);
			}
			AbilityEndedHandle.Reset();
		}
	};

	static_assert(std::is_trivially_copyable_v<FEnemyAttackBTTMemory>);
}

UEnemyAttackBTT::UEnemyAttackBTT()
{
	NodeName = TEXT("Enemy Attack");
	bNotifyTaskFinished = true;
	AbilityTag = RATags::Ability_EnemyAttack;
}

EBTNodeResult::Type UEnemyAttackBTT::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// BT memory offsets are four-byte aligned, while FDelegateHandle can require eight.
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
	const AAIController* AI = OwnerComp.GetAIOwner();
	const AEnemyChar* Enemy = AI ? Cast<AEnemyChar>(AI->GetPawn()) : nullptr;
	if (!Enemy || !Enemy->CanAct() || !AbilityTag.IsValid())
	{
		return EBTNodeResult::Failed;
	}

	UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent();
	Memory.ASC = ASC;
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));

	// An ability can end inside TryActivateAbilitiesByTag, before the task starts waiting.
	EBTNodeResult::Type Result = EBTNodeResult::InProgress;
	const FDelegateHandle DuringActivation = ASC->OnAbilityEnded.AddLambda([this, &Result](const FAbilityEndedData& Data)
	{
		if (Result == EBTNodeResult::InProgress && Data.AbilityThatEnded && Data.AbilityThatEnded->GetAssetTags().HasTag(AbilityTag))
		{
			Result = Data.bWasCancelled ? EBTNodeResult::Failed : EBTNodeResult::Succeeded;
		}
	});

	const bool bActivated = ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(AbilityTag));
	ASC->OnAbilityEnded.Remove(DuringActivation);
	if (!bActivated)
	{
		return EBTNodeResult::Failed;
	}
	if (Result != EBTNodeResult::InProgress)
	{
		return Result;
	}

	Memory.AbilityEndedHandle = ASC->OnAbilityEnded.AddWeakLambda(&OwnerComp, [this, &OwnerComp](const FAbilityEndedData& Data)
	{
		if (Data.AbilityThatEnded && Data.AbilityThatEnded->GetAssetTags().HasTag(AbilityTag)
			&& OwnerComp.GetTaskStatus(this) == EBTTaskStatus::Active)
		{
			FinishLatentTask(OwnerComp, Data.bWasCancelled ? EBTNodeResult::Failed : EBTNodeResult::Succeeded);
		}
	});
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UEnemyAttackBTT::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
	Memory.Unsubscribe();
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
	if (UAbilitySystemComponent* ASC = Memory.ASC.Get())
	{
		const FGameplayTagContainer AttackTags(AbilityTag);
		ASC->CancelAbilities(&AttackTags);
	}
	return EBTNodeResult::Aborted;
}

void UEnemyAttackBTT::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
	Memory.Unsubscribe();
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

uint16 UEnemyAttackBTT::GetInstanceMemorySize() const
{
	return sizeof(FEnemyAttackBTTMemory);
}
