#include "GAS/Ability/EnemyProjectileGA.h"

#include "Enemy/EnemyProjectileAct.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

bool UEnemyProjectileGA::HandleProjectileHit(AActor* Target)
{
	// Each projectile tracks its own overlaps, including after a later shot starts.
	HitActors.Reset();
	return ApplyHitToTarget(Target);
}

void UEnemyProjectileGA::StartAttack()
{
	if (WindupTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyProjectileGA::FireProjectile, WindupTime);
	}
	else
	{
		FireProjectile();
	}
}

void UEnemyProjectileGA::FireProjectile()
{
	APawn* Avatar = Cast<APawn>(GetAvatarActorFromActorInfo());
	UWorld* World = GetWorld();
	if (!IsValid(Avatar) || !World)
	{
		FinishAttack();
		return;
	}

	if (ProjectileClass)
	{
		const FVector Direction = GetAttackDirection();
		const FVector Location = Avatar->GetActorLocation() + Direction * SpawnForwardOffset + FVector::UpVector * SpawnHeight;
		const FTransform SpawnTransform(Direction.Rotation(), Location);
		AEnemyProjectileAct* Projectile = World->SpawnActorDeferred<AEnemyProjectileAct>(ProjectileClass, SpawnTransform,
			Avatar, Avatar, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Projectile)
		{
			Projectile->InitializeProjectile(this);
			Projectile->FinishSpawning(SpawnTransform);
		}
	}

	if (IsActive())
	{
		if (RecoveryTime > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyProjectileGA::FinishAttack, RecoveryTime);
		}
		else
		{
			FinishAttack();
		}
	}
}
