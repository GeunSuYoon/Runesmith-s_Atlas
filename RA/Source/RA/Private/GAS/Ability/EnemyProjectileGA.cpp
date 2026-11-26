#include "GAS/Ability/EnemyProjectileGA.h"

#include "Enemy/EnemyProjectileAct.h"

bool UEnemyProjectileGA::HandleProjectileHit(AActor* Target)
{
	return ApplyHitToTarget(Target);
}

void UEnemyProjectileGA::StartAttack()
{
	// T016: 헤더 동작 계약 1~3
	FinishAttack();
}

void UEnemyProjectileGA::FireProjectile()
{
	// T016: 헤더 동작 계약 2
}
