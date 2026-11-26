#include "GAS/Ability/EnemyAttackGA.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Enemy/EnemyChar.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"

UEnemyAttackGA::UEnemyAttackGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AttackTags;
	AttackTags.AddTag(RATags::Ability_EnemyAttack);
	SetAssetTags(AttackTags);
	ActivationOwnedTags.AddTag(RATags::Ability_EnemyAttack);

	ActivationBlockedTags.AddTag(RATags::State_Staggered);
	ActivationBlockedTags.AddTag(RATags::Status_Stun);
	ActivationBlockedTags.AddTag(RATags::Status_Knockback);
	ActivationBlockedTags.AddTag(RATags::State_Dead);
}

bool UEnemyAttackGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	// T016: Super + 쿨다운
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UEnemyAttackGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// T016: 클래스 주석의 ActivateAbility 계약. 지금은 바로 끝낸다.
	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
}

void UEnemyAttackGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// T016: 타이머 정리, 몽타주 정지, 종료 시각 기록
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyAttackGA::FinishAttack()
{
	// T016: EndAbility(취소 아님)
}

bool UEnemyAttackGA::ApplyHitToTarget(AActor* Target)
{
	// T016: 클래스 주석의 ApplyHitToTarget 계약
	return false;
}

AActor* UEnemyAttackGA::GetAttackTarget() const
{
	const AEnemyChar* Enemy = Cast<AEnemyChar>(GetAvatarActorFromActorInfo());
	return Enemy ? Enemy->GetCombatTarget() : nullptr;
}
