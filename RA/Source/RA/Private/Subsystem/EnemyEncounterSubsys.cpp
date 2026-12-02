#include "Subsystem/EnemyEncounterSubsys.h"

#include "Data/DungeonDefinitionDA.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "TimerManager.h"

void UEnemyEncounterSubsys::Deinitialize()
{
	if (bBoundToRuneChoice)
	{
		GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
		if (URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>())
		{
			RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &UEnemyEncounterSubsys::OnRuneChoiceResolved);
		}
		bBoundToRuneChoice = false;
	}

	Alive.Reset();
	EnemyKeys.Reset();
	RewardRolledKeys.Reset();
	bRewardStreamInitialized = false;
	PendingRewards = 0;
	RunKillCounts.Reset();
	ActiveBosses.Reset();
	OnEncounterCleared.Clear();
	OnBossChanged.Clear();
	OnEnemyKilled.Clear();

	Super::Deinitialize();
}

void UEnemyEncounterSubsys::RegisterEnemy(AEnemyChar* Enemy)
{
	if (!IsValid(Enemy) || Enemy->GetWorld() != GetWorld() || Enemy->IsDead() || EnemyKeys.Contains(Enemy))
	{
		return;
	}

	const FEnemyEncounterKey Key = MakeKey(Enemy);
	EnemyKeys.Add(Enemy, Key);
	++Alive.FindOrAdd(Key);

	if (Enemy->IsBoss())
	{
		ActiveBosses.Add(Enemy);
		OnBossChanged.Broadcast(Enemy, true);
	}
}

void UEnemyEncounterSubsys::UnregisterEnemy(AEnemyChar* Enemy)
{
	FEnemyEncounterKey Key;
	if (EnemyKeys.RemoveAndCopyValue(Enemy, Key))
	{
		int32& Count = Alive.FindChecked(Key);
		if (--Count == 0)
		{
			Alive.Remove(Key);
		}

		if (ActiveBosses.Remove(Enemy) > 0)
		{
			OnBossChanged.Broadcast(Enemy, false);
		}
	}
}

void UEnemyEncounterSubsys::NotifyEnemyDied(AEnemyChar* Enemy, AActor* Killer)
{
	const FEnemyEncounterKey* RegisteredKey = EnemyKeys.Find(Enemy);
	if (!RegisteredKey)
	{
		return;
	}

	const FEnemyEncounterKey Key = *RegisteredKey;
	++RunKillCounts.FindOrAdd(Enemy->GetClass());
	UnregisterEnemy(Enemy);
	OnEnemyKilled.Broadcast(Enemy);
	if (GetAliveCount(Key) == 0)
	{
		OnEncounterCleared.Broadcast(Key, Killer);
		RollCombatReward(Key);
	}
}

int32 UEnemyEncounterSubsys::GetAliveCount(const FEnemyEncounterKey& Key) const
{
	const int32* Count = Alive.Find(Key);
	return Count ? *Count : 0;
}

int32 UEnemyEncounterSubsys::GetRunKillCount(TSubclassOf<AEnemyChar> EnemyClass) const
{
	if (!EnemyClass)
	{
		return 0;
	}

	int32 Total = 0;
	for (const TPair<TWeakObjectPtr<UClass>, int32>& Pair : RunKillCounts)
	{
		const UClass* KilledClass = Pair.Key.Get();
		if (KilledClass && KilledClass->IsChildOf(EnemyClass))
		{
			Total += Pair.Value;
		}
	}
	return Total;
}

AEnemyChar* UEnemyEncounterSubsys::GetActiveBoss() const
{
	for (int32 Index = ActiveBosses.Num() - 1; Index >= 0; --Index)
	{
		if (AEnemyChar* Boss = ActiveBosses[Index].Get())
		{
			return Boss;
		}
	}
	return nullptr;
}

FEnemyEncounterKey UEnemyEncounterSubsys::MakeKey(const AEnemyChar* Enemy) const
{
	const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>();
	FIntPoint Coord;
	if (Dungeon && Dungeon->GetDefinition() && Dungeon->WorldToCell(Enemy->GetActorLocation(), Coord))
	{
		return { Dungeon->GetCurrentFloor(), Coord };
	}
	return {};
}

void UEnemyEncounterSubsys::RollCombatReward(const FEnemyEncounterKey& Key)
{
	bool bAlreadyRolled;
	RewardRolledKeys.Add(Key, &bAlreadyRolled);
	if (bAlreadyRolled)
	{
		return;
	}

	const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>();
	const UDungeonDefinitionDA* Definition = Dungeon ? Dungeon->GetDefinition() : nullptr;
	if (!Definition || Key.FloorIndex != Dungeon->GetCurrentFloor())
	{
		return;
	}

	if (Definition->bCombatRewardRoomsOnly)
	{
		FDungeonCell Cell;
		if (!Dungeon->GetCell(Key.Coord, Cell) || !Cell.bIsRoom)
		{
			return;
		}
	}

	if (!bRewardStreamInitialized)
	{
		// 3지선다 추첨(URuneChoiceSubsys)도 같은 RunSeed로 시작하므로, 두 난수열이 같은 수를 내지 않게 고정 솔트를 섞는다.
		constexpr uint32 RewardStreamSalt = 0x45E7C0DEu;
		RewardStream.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Dungeon->GetRunSeed()), RewardStreamSalt)));
		bRewardStreamInitialized = true;
	}
	if (RewardStream.FRand() < Definition->CombatRewardChance)
	{
		RequestReward();
	}
}

void UEnemyEncounterSubsys::RequestReward()
{
	URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
	if (!RuneChoice)
	{
		return;
	}

	APawn* Chooser = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!RuneChoice->RequestCombatRewardChoice(Chooser, this) && RuneChoice->HasPendingChoice())
	{
		++PendingRewards;
		if (!bBoundToRuneChoice)
		{
			RuneChoice->OnRuneChoiceResolved.AddDynamic(this, &UEnemyEncounterSubsys::OnRuneChoiceResolved);
			bBoundToRuneChoice = true;
		}
	}
}

void UEnemyEncounterSubsys::OnRuneChoiceResolved(UObject* Source, URuneDefinitionDA* ChosenRune)
{
	if (PendingRewards == 0)
	{
		return;
	}

	// Let the current resolution finish broadcasting before opening the next choice.
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
		while (PendingRewards > 0 && RuneChoice && !RuneChoice->HasPendingChoice())
		{
			--PendingRewards;
			RequestReward();
		}
	}));
}
