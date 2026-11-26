#include "GAS/Ability/ItemReturnGA.h"

#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"

// 본문: T020

bool UItemReturnGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return false;
}

void UItemReturnGA::UseItem()
{
}
