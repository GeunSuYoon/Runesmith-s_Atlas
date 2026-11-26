#include "GAS/Ability/ItemUseGA.h"

#include "Data/ItemDefinitionDA.h"
#include "GAS/RAGameplayTags.h"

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
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	OnItemUsed();
	UseItem();
	if (bEndImmediately && IsActive())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}
}

const UItemDefinitionDA* UItemUseGA::GetItemDefinition() const
{
	return Cast<UItemDefinitionDA>(GetCurrentSourceObject());
}
