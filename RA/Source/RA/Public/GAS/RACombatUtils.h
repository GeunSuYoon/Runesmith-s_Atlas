#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;

/**
 * 전투 판정 공용 함수 (M2-4, 본문 T014). 클래스가 아닌 네임스페이스 함수 모음이다(RATags와 같은 방식).
 * 플레이어 콤보(UComboAttackGA)와 적 공격(UEnemyAttackGA 계열·AEnemyProjectileAct)이 같은 규칙으로 대상을 고른다.
 */
namespace RACombat
{
	/**
	 * 두 ASC가 같은 진영인지. 둘 다 Team 부모 태그 아래 태그(Team.Player / Team.Enemy)를 가지고 그중 하나라도 같으면 true.
	 * 어느 한쪽이라도 진영 태그가 없으면 false (금 간 벽·허수아비처럼 진영 없는 대상은 누구에게나 맞는다).
	 */
	RA_API bool IsSameTeam(const UAbilitySystemComponent* A, const UAbilitySystemComponent* B);

	/**
	 * 공격 대상이 될 수 있는지: Target이 유효하고 State.Dead가 없으며, bIgnoreSameTeam이면 IsSameTeam이 아니다.
	 * Source == Target이면 false.
	 */
	RA_API bool IsValidAttackTarget(const UAbilitySystemComponent* Source, const UAbilitySystemComponent* Target, bool bIgnoreSameTeam = true);
}
