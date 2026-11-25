#include "GAS/Ability/RuneFollowUpGA.h"

#include "Rune/RuneEffectAct.h"

// T009: 헤더 계약대로 구현한다.

URuneFollowUpGA::URuneFollowUpGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void URuneFollowUpGA::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
}

void URuneFollowUpGA::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnRemoveAbility(ActorInfo, Spec);
}

void URuneFollowUpGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void URuneFollowUpGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void URuneFollowUpGA::ExecuteFollowUp()
{
}

void URuneFollowUpGA::OnDelayResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload)
{
}

void URuneFollowUpGA::OnActivationResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload)
{
}
