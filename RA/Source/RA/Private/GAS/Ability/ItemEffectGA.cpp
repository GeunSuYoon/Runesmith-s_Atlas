#include "GAS/Ability/ItemEffectGA.h"

#include "GameplayEffect.h"

void UItemEffectGA::UseItem()
{
	for (const TSubclassOf<UGameplayEffect>& Effect : SelfEffects)
	{
		if (!Effect)
		{
			continue;
		}
		const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Effect, GetAbilityLevel());
		if (!Spec.IsValid())
		{
			continue;
		}
		for (const auto& Magnitude : SetByCallerMagnitudes)
		{
			Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
		}
		ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, Spec);
	}
}
