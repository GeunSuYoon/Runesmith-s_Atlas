#include "GAS/Ability/EnemyHazardGA.h"

#include "Enemy/EnemyHazardAct.h"

// 본문은 T033(Codex)이 채운다. 헤더의 동작 계약을 따른다.

void UEnemyHazardGA::StartAttack()
{
	// T033: WindupTime → EndWindup → SpawnHazards → RecoveryTime → FinishAttack
	FinishAttack();
}

bool UEnemyHazardGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	// T033: 첫 장판 자리의 정사각형
	return false;
}

void UEnemyHazardGA::SpawnHazards()
{
	// T033
}

float UEnemyHazardGA::GetCastDistance() const
{
	// T033
	return CastRange;
}
