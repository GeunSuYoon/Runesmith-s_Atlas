#include "GAS/Ability/EnemyReactGA.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GAS/RAGameplayTags.h"

UEnemyReactGA::UEnemyReactGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	ActivationBlockedTags.AddTag(RATags::State_Dead);
}

void UEnemyReactGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// T016: 헤더 동작 계약
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
