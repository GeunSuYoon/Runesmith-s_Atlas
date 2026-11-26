#include "GAS/RACombatUtils.h"

#include "AbilitySystemComponent.h"
#include "GAS/RAGameplayTags.h"

namespace RACombat
{
	bool IsSameTeam(const UAbilitySystemComponent* A, const UAbilitySystemComponent* B)
	{
		// T014: 헤더 계약
		return false;
	}

	bool IsValidAttackTarget(const UAbilitySystemComponent* Source, const UAbilitySystemComponent* Target, bool bIgnoreSameTeam)
	{
		// T014: 헤더 계약
		return Target != nullptr && Source != Target;
	}
}
