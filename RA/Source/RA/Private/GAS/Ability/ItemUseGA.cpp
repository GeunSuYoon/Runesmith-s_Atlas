#include "GAS/Ability/ItemUseGA.h"

#include "Data/ItemDefinitionDA.h"
#include "GAS/RAGameplayTags.h"

// 본문: T020

UItemUseGA::UItemUseGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer ItemTags;
	ItemTags.AddTag(RATags::Ability_Item);
	SetAssetTags(ItemTags);
	ActivationOwnedTags.AddTag(RATags::Ability_Item);
	ActivationBlockedTags.AddTag(RATags::State_Dead);
}

void UItemUseGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
}

const UItemDefinitionDA* UItemUseGA::GetItemDefinition() const
{
	return nullptr;
}
