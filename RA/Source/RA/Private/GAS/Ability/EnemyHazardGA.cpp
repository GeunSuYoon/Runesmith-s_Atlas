#include "GAS/Ability/EnemyHazardGA.h"

#include "Components/CapsuleComponent.h"
#include "Enemy/EnemyHazardAct.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "RA.h"
#include "TimerManager.h"

void UEnemyHazardGA::StartAttack()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		FinishAttack();
		return;
	}

	const auto CastHazards = [this]()
	{
		if (!IsActive())
		{
			return;
		}

		EndWindup();
		if (IsActive())
		{
			SpawnHazards();
		}
		if (!IsActive())
		{
			return;
		}

		const float RecoveryDelay = GetTimeAfterAttack();
		if (UWorld* AttackWorld = GetWorld(); AttackWorld && RecoveryDelay > 0.f)
		{
			AttackWorld->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyHazardGA::FinishAttack, RecoveryDelay);
		}
		else
		{
			FinishAttack();
		}
	};

	const float WindupDelay = GetTimeBeforeAttack();
	if (WindupDelay > 0.f)
	{
		World->GetTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateWeakLambda(this, CastHazards), WindupDelay, false);
	}
	else
	{
		CastHazards();
	}
}

bool UEnemyHazardGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	const AEnemyHazardAct* HazardDefault = HazardClass.GetDefaultObject();
	if (!HazardDefault)
	{
		return false;
	}

	LockedCastDistance = GetCastDistance();
	const float Radius = HazardDefault->GetRadius();
	OutStart = LockedCastDistance - Radius;
	OutLength = Radius * 2.f;
	OutWidth = OutLength;
	return true;
}

void UEnemyHazardGA::SpawnHazards()
{
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UWorld* World = GetWorld();
	if (!IsValid(Avatar) || !World)
	{
		return;
	}
	if (!HazardClass)
	{
		UE_LOG(LogRA, Warning, TEXT("[EnemyAI] %s %s has no hazard class"), *Avatar->GetName(), *GetName());
		return;
	}

	const FVector Direction = GetAttackDirection();
	FVector FirstLocation = Avatar->GetActorLocation() + Direction * GetCastDistance();
	FirstLocation.Z -= Avatar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	ActiveHazards.RemoveAll([](const TWeakObjectPtr<AEnemyHazardAct>& Hazard) { return !Hazard.IsValid(); });
	int32 SpawnedCount = 0;
	for (int32 Index = 0; Index < HazardCount && IsActive() && IsValid(Avatar); ++Index)
	{
		FVector Location = FirstLocation;
		if (Index > 0)
		{
			const FVector2D Offset = FMath::RandPointInCircle(HazardScatterRadius);
			Location += FVector(Offset.X, Offset.Y, 0.f);
		}

		const FTransform SpawnTransform(Direction.Rotation(), Location);
		AEnemyHazardAct* Hazard = World->SpawnActorDeferred<AEnemyHazardAct>(HazardClass, SpawnTransform,
			Avatar, Avatar, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Hazard)
		{
			Hazard->InitializeHazard(GetAbilitySystemComponentFromActorInfo(), TargetEffects, HazardLifeSpanOverride);
			Hazard->FinishSpawning(SpawnTransform);
			++SpawnedCount;
			if (IsValid(Hazard))
			{
				ActiveHazards.Add(Hazard);
			}
		}
	}

	ActiveHazards.RemoveAll([](const TWeakObjectPtr<AEnemyHazardAct>& Hazard) { return !Hazard.IsValid(); });
	while (MaxActiveHazards > 0 && ActiveHazards.Num() > MaxActiveHazards)
	{
		const TWeakObjectPtr<AEnemyHazardAct> Oldest = ActiveHazards[0];
		ActiveHazards.RemoveAt(0, EAllowShrinking::No);
		if (AEnemyHazardAct* Hazard = Oldest.Get())
		{
			Hazard->Destroy();
		}
	}
	UE_LOG(LogRA, Verbose, TEXT("[EnemyAI] %s %s spawned %d hazards"), *GetNameSafe(Avatar), *GetName(), SpawnedCount);
}

float UEnemyHazardGA::GetCastDistance() const
{
	if (GetLockedAttackLength() >= 0.f)
	{
		return LockedCastDistance;
	}

	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const AActor* Target = GetAttackTarget();
	const float Distance = IsValid(Avatar) && IsValid(Target)
		? FVector::Dist2D(Avatar->GetActorLocation(), Target->GetActorLocation()) : CastRange;
	return FMath::Clamp(Distance, 0.f, CastRange);
}
