#include "GAS/RACombatUtils.h"

#include "AbilitySystemComponent.h"
#include "GAS/RAGameplayTags.h"

namespace RACombat
{
	bool IsSameTeam(const UAbilitySystemComponent* A, const UAbilitySystemComponent* B)
	{
		if (!IsValid(A) || !IsValid(B))
		{
			return false;
		}

		static const FGameplayTagContainer TeamFilter(FGameplayTag::RequestGameplayTag(TEXT("Team")));
		FGameplayTagContainer TeamA = A->GetOwnedGameplayTags().Filter(TeamFilter);
		const FGameplayTagContainer TeamB = B->GetOwnedGameplayTags().Filter(TeamFilter);
		TeamA.RemoveTag(TeamFilter.First());
		return TeamA.HasAnyExact(TeamB);
	}

	bool IsValidAttackTarget(const UAbilitySystemComponent* Source, const UAbilitySystemComponent* Target, bool bIgnoreSameTeam)
	{
		return IsValid(Target) && Source != Target
			&& !Target->HasMatchingGameplayTag(RATags::State_Dead)
			&& (!bIgnoreSameTeam || !IsSameTeam(Source, Target));
	}
}
