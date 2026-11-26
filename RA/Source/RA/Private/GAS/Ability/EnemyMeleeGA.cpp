#include "GAS/Ability/EnemyMeleeGA.h"

#include "DrawDebugHelpers.h"

void UEnemyMeleeGA::StartAttack()
{
	// T016: 헤더 동작 계약 1~3
	FinishAttack();
}

void UEnemyMeleeGA::PerformHit()
{
	// T016: 헤더 동작 계약 2
}
