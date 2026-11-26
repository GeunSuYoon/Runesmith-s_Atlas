#include "GAS/Ability/ItemFlareGA.h"

#include "Subsystem/DungeonSubsys.h"

// 본문: T020

bool UItemFlareGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return false;
}

void UItemFlareGA::UseItem()
{
}
