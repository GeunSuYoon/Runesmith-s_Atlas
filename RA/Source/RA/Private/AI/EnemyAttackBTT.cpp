#include "AI/EnemyAttackBTT.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Enemy/EnemyChar.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "GAS/RAGameplayTags.h"

#include <type_traits>

namespace
{
	struct FEnemyAttackBTTMemory
	{
		FDelegateHandle AbilityEndedHandle;
		TWeakObjectPtr<UAbilitySystemComponent> ASC;
		/** 활성화하지 못해(쿨다운) 매 틱 다시 시도하는 중 */
		bool bWaitingForActivation = false;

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

	/**
	 * Tag를 가진 어빌리티 중 하나만 고른다 (M3-1 패턴 선택). 활성화할 수 있고(CanActivateAbility) 목표 거리가 패턴 거리 조건 안인 것 중
	 * PatternWeight 비중으로 하나(UEnemyAttackGA가 아닌 어빌리티는 비중 1, 거리 조건 없음). 고를 것이 없으면 무효 핸들.
	 */
	FGameplayAbilitySpecHandle PickAttackPattern(UAbilitySystemComponent& ASC, const AEnemyChar& Enemy, const FGameplayTag& Tag)
	{
		TArray<FGameplayAbilitySpec*> Specs;
		ASC.GetActivatableGameplayAbilitySpecsByAllMatchingTags(FGameplayTagContainer(Tag), Specs, false);

		const AActor* Target = Enemy.GetCombatTarget();
		const float Distance = IsValid(Target) ? FVector::Dist2D(Target->GetActorLocation(), Enemy.GetActorLocation()) : 0.f;
		const FGameplayAbilityActorInfo* ActorInfo = ASC.AbilityActorInfo.Get();

		TArray<TPair<FGameplayAbilitySpecHandle, float>, TInlineAllocator<8>> Candidates;
		float TotalWeight = 0.f;
		for (const FGameplayAbilitySpec* Spec : Specs)
		{
			const UGameplayAbility* Ability = Spec ? Spec->Ability.Get() : nullptr;
			if (!Ability || Spec->IsActive() || !Ability->CanActivateAbility(Spec->Handle, ActorInfo))
			{
				continue;
			}

			float Weight = 1.f;
			if (const UEnemyAttackGA* Attack = Cast<UEnemyAttackGA>(Ability))
			{
				if (!Attack->IsPatternInRange(Distance))
				{
					continue;
				}
				Weight = Attack->GetPatternWeight();
			}
			if (Weight > 0.f)
			{
				Candidates.Emplace(Spec->Handle, Weight);
				TotalWeight += Weight;
			}
		}

		float Roll = FMath::FRand() * TotalWeight;
		for (const TPair<FGameplayAbilitySpecHandle, float>& Candidate : Candidates)
		{
			Roll -= Candidate.Value;
			if (Roll <= 0.f)
			{
				return Candidate.Key;
			}
		}
		return Candidates.Num() > 0 ? Candidates.Last().Key : FGameplayAbilitySpecHandle();
	}
}

UEnemyAttackBTT::UEnemyAttackBTT()
{
	NodeName = TEXT("Enemy Attack");
	bNotifyTaskFinished = true;
	bNotifyTick = true;
	AbilityTag = RATags::Ability_EnemyAttack;

	WaitWhileKey.SelectedKeyName = TEXT("InAttackRange");
	WaitWhileKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyAttackBTT, WaitWhileKey));
}

EBTNodeResult::Type UEnemyAttackBTT::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// BT memory offsets are four-byte aligned, while FDelegateHandle can require eight.
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));

	const EBTNodeResult::Type Result = TryStartAttack(OwnerComp, NodeMemory);
	if (Result != EBTNodeResult::Failed || !bWaitUntilReady)
	{
		return Result;
	}

	const AAIController* AI = OwnerComp.GetAIOwner();
	const AEnemyChar* Enemy = AI ? Cast<AEnemyChar>(AI->GetPawn()) : nullptr;
	if (!Enemy || !Enemy->CanAct())
	{
		return EBTNodeResult::Failed;
	}

	// 쿨다운 등으로 지금은 못 쓴다: 제자리에서 기다리며 TickTask에서 다시 시도한다.
	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
	Memory.bWaitingForActivation = true;
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
	return EBTNodeResult::InProgress;
}

void UEnemyAttackBTT::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
	if (!Memory.bWaitingForActivation)
	{
		return;
	}

	const AAIController* AI = OwnerComp.GetAIOwner();
	const AEnemyChar* Enemy = AI ? Cast<AEnemyChar>(AI->GetPawn()) : nullptr;
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const bool bKeyHolds = !Blackboard || Blackboard->GetKeyID(WaitWhileKey.SelectedKeyName) == FBlackboard::InvalidKey
		|| Blackboard->GetValueAsBool(WaitWhileKey.SelectedKeyName);
	if (!Enemy || !Enemy->CanAct() || !bKeyHolds)
	{
		Memory.bWaitingForActivation = false;
		FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	const EBTNodeResult::Type Result = TryStartAttack(OwnerComp, NodeMemory);
	if (Result == EBTNodeResult::Failed)
	{
		return;
	}

	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
	Memory.bWaitingForActivation = false;
	FMemory::Memcpy(NodeMemory, &Memory, sizeof(Memory));
	if (Result != EBTNodeResult::InProgress)
	{
		FinishLatentTask(OwnerComp, Result);
	}
}

EBTNodeResult::Type UEnemyAttackBTT::TryStartAttack(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FEnemyAttackBTTMemory Memory;
	FMemory::Memcpy(&Memory, NodeMemory, sizeof(Memory));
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

	// 공격 GA가 여럿이면 하나만 고른다 (M3-1). 예전 TryActivateAbilitiesByTag는 같은 태그 어빌리티를 모두 활성화했다.
	const FGameplayAbilitySpecHandle Picked = PickAttackPattern(*ASC, *Enemy, AbilityTag);
	const bool bActivated = Picked.IsValid() && ASC->TryActivateAbility(Picked);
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
