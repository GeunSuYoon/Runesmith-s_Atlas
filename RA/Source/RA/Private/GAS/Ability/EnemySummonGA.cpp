#include "GAS/Ability/EnemySummonGA.h"
#include "Framework/RAProfiling.h"

#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "RA.h"
#include "TimerManager.h"

bool UEnemySummonGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (SummonEntries.IsEmpty() || (MaxAliveSummons > 0 && GetAliveSummonCount() >= MaxAliveSummons))
	{
		return false;
	}
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

int32 UEnemySummonGA::GetAliveSummonCount() const
{
	SummonedEnemies.RemoveAll([](const TWeakObjectPtr<AEnemyChar>& Enemy) { return !Enemy.IsValid() || Enemy->IsDead(); });
	return SummonedEnemies.Num();
}

void UEnemySummonGA::StartAttack()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		FinishAttack();
		return;
	}

	const auto Summon = [this]()
	{
		if (!IsActive())
		{
			return;
		}
		EndWindup();
		if (IsActive())
		{
			SpawnSummons();
		}
		if (!IsActive())
		{
			return;
		}
		const float After = GetTimeAfterAttack();
		if (UWorld* AttackWorld = GetWorld(); AttackWorld && After > 0.f)
		{
			AttackWorld->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemySummonGA::FinishAttack, After);
		}
		else
		{
			FinishAttack();
		}
	};

	const float Before = GetTimeBeforeAttack();
	if (Before > 0.f)
	{
		World->GetTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateWeakLambda(this, Summon), Before, false);
	}
	else
	{
		Summon();
	}
}

void UEnemySummonGA::SpawnSummons()
{
	RA_PROFILE_SCOPE(RA_SpawnSummons);
	RA_PROFILE_MARK(TEXT("RA Summon"));
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!IsValid(Avatar) || !World)
	{
		return;
	}

	float TotalWeight = 0.f;
	for (const FEnemySummonEntry& Entry : SummonEntries)
	{
		TotalWeight += Entry.EnemyClass ? FMath::Max(0.f, Entry.Weight) : 0.f;
	}
	if (TotalWeight <= 0.f)
	{
		UE_LOG(LogRA, Warning, TEXT("[EnemyAI] %s %s has no summon class"), *Avatar->GetName(), *GetName());
		return;
	}

	const int32 Room = MaxAliveSummons > 0 ? MaxAliveSummons - GetAliveSummonCount() : SummonCount;
	const int32 Count = FMath::Min(SummonCount, Room);
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const float StartAngle = FMath::FRandRange(0.f, 360.f);
	int32 Spawned = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		TSubclassOf<AEnemyChar> Class;
		float Roll = FMath::FRand() * TotalWeight;
		for (const FEnemySummonEntry& Entry : SummonEntries)
		{
			if (!Entry.EnemyClass || Entry.Weight <= 0.f)
			{
				continue;
			}
			Class = Entry.EnemyClass;
			Roll -= Entry.Weight;
			if (Roll <= 0.f)
			{
				break;
			}
		}

		const float Angle = FMath::DegreesToRadians(StartAngle + 360.f * Index / FMath::Max(Count, 1));
		const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
		const FVector Start = Avatar->GetActorLocation();
		FVector Location = Start + Direction * SummonRadius;

		// 벽·문에 막히면 그 앞에 놓는다(벽 너머 다른 칸에 나오지 않게).
		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemySummonPlacement), false, Avatar);
		TArray<FHitResult> Hits;
		World->LineTraceMultiByObjectType(Hits, Start, Location, ObjectParams, QueryParams);
		for (const FHitResult& Hit : Hits)
		{
			const UPrimitiveComponent* HitComp = Hit.GetComponent();
			if (HitComp && HitComp->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
			{
				const float Allowed = FMath::Max(0.f, Hit.Distance - WallPullback);
				Location = Start + Direction * Allowed;
				break;
			}
		}

		FNavLocation Projected;
		if (Nav && Nav->ProjectPointToNavigation(Location, Projected, FVector(60.f, 60.f, 300.f)))
		{
			Location = Projected.Location + FVector(0.f, 0.f, 100.f);
		}

		const FTransform SpawnTransform(Avatar->GetActorRotation(), Location);
		AEnemyChar* Enemy = World->SpawnActorDeferred<AEnemyChar>(Class, SpawnTransform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Enemy)
		{
			continue;
		}
		Enemy->SetDropsEnabled(bSummonsDropLoot);
		Enemy->FinishSpawning(SpawnTransform);
		if (IsValid(Enemy))
		{
			SummonedEnemies.Add(Enemy);
			if (bSummonsDieWithOwner)
			{
				if (AEnemyChar* Owner = Cast<AEnemyChar>(Avatar))
				{
					Owner->AddLinkedMinion(Enemy);
				}
			}
			++Spawned;
			OnSummoned(Enemy);
		}
	}
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s summoned %d (alive %d)"), *Avatar->GetName(), Spawned, GetAliveSummonCount());
}
