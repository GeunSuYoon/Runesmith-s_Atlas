#include "Enemy/EnemyChar.h"

#include "AbilitySystemComponent.h"
#include "AI/EnemyAIC.h"
#include "GAS/RAGameplayTags.h"

AEnemyChar::AEnemyChar()
{
	AIControllerClass = AEnemyAIC::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	ActionBlockedTags.AddTag(RATags::State_Staggered);
	ActionBlockedTags.AddTag(RATags::Status_Stun);
	ActionBlockedTags.AddTag(RATags::Status_Knockback);
	ActionBlockedTags.AddTag(RATags::State_Dead);
}

bool AEnemyChar::CanAct() const
{
	// T015: 살아 있고 ActionBlockedTags 중 하나도 없으면 true
	return !IsDead();
}

void AEnemyChar::BeginPlay()
{
	Super::BeginPlay();

	// T015: UEnemyEncounterSubsys::RegisterEnemy, ActionBlockedTags 태그 이벤트 등록 (헤더 계약)
}

void AEnemyChar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// T015: 죽지 않고 사라지면 UEnemyEncounterSubsys::UnregisterEnemy
	Super::EndPlay(EndPlayReason);
}

void AEnemyChar::HandleDeath()
{
	Super::HandleDeath();

	// T015: 헤더 HandleDeath 계약 1~6
}

void AEnemyChar::OnActionBlockedTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// T015: NewCount > 0이면 OnActionBlocked
}

void AEnemyChar::OnActionBlocked()
{
	// T015: Ability.EnemyAttack 취소 + StopMovement
}

void AEnemyChar::SpawnDrops()
{
	// T015: DropTable 판정 → ALootDropAct 스폰
}
