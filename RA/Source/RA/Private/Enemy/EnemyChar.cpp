#include "Enemy/EnemyChar.h"

AEnemyChar::AEnemyChar()
{
}

void AEnemyChar::HandleDeath()
{
	Super::HandleDeath();

	// M2-4: 이동·충돌 끄기, OnEnemyDied, Event.Rune.EnemyKill 전송, DeathLifeSpan 후 제거 (헤더의 동작 계약)
}
