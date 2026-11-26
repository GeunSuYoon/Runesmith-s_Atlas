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
	if (MaxActivations > 0 && ActivationCount >= MaxActivations)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (SelfEffect)
	{
		const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(SelfEffect, GetAbilityLevel());
		if (Spec.IsValid())
		{
			for (const TPair<FGameplayTag, float>& Magnitude : SelfEffectSetByCallers)
			{
				Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
			}
			ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
		}
	}

	++ActivationCount;
	OnReacted(TriggerEventData ? const_cast<AActor*>(TriggerEventData->Instigator.Get()) : nullptr);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
