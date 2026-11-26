#include "Subsystem/EnemyEncounterSubsys.h"

#include "Data/DungeonDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Enemy/EnemyChar.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/RuneChoiceSubsys.h"

void UEnemyEncounterSubsys::Deinitialize()
{
	// T015: OnRuneChoiceResolved 구독 해제, 상태 비우기
	Super::Deinitialize();
}

void UEnemyEncounterSubsys::RegisterEnemy(AEnemyChar* Enemy)
{
	// T015: 헤더 동작 계약
}

void UEnemyEncounterSubsys::UnregisterEnemy(AEnemyChar* Enemy)
{
	// T015: 헤더 동작 계약
}

void UEnemyEncounterSubsys::NotifyEnemyDied(AEnemyChar* Enemy, AActor* Killer)
{
	// T015: 헤더 동작 계약
}

int32 UEnemyEncounterSubsys::GetAliveCount(const FEnemyEncounterKey& Key) const
{
	const int32* Count = Alive.Find(Key);
	return Count ? *Count : 0;
}

FEnemyEncounterKey UEnemyEncounterSubsys::MakeKey(const AEnemyChar* Enemy) const
{
	// T015: UDungeonSubsys 지형이 있으면 (현재 층, 칸), 없으면 기본 키
	return FEnemyEncounterKey();
}

void UEnemyEncounterSubsys::RollCombatReward(const FEnemyEncounterKey& Key)
{
	// T015: 헤더 동작 계약 "전투 보상 판정"
}

void UEnemyEncounterSubsys::RequestReward()
{
	// T015: 헤더 동작 계약 "RequestReward"
}

void UEnemyEncounterSubsys::OnRuneChoiceResolved(UObject* Source, URuneDefinitionDA* ChosenRune)
{
	// T015: PendingRewards가 있으면 하나 줄이고 RequestReward
}
