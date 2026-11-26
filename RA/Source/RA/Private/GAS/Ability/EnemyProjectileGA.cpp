#include "GAS/Ability/EnemyProjectileGA.h"

#include "Data/EnemyDataRow.h"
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

void UEnemyProjectileGA::ApplyEnemyData(const FEnemyDataRow& Data)
{
	Super::ApplyEnemyData(Data);
	ProjectileSpeedOverride = Data.ProjectileSpeed;
	ProjectileMaxDistanceOverride = Data.ProjectileMaxDistance;
}

bool UEnemyProjectileGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	const AEnemyProjectileAct* ProjectileCDO = ProjectileClass ? ProjectileClass->GetDefaultObject<AEnemyProjectileAct>() : nullptr;
	if (!ProjectileCDO)
	{
		return false;
	}
	OutStart = SpawnForwardOffset;
	OutLength = ProjectileMaxDistanceOverride > 0.f ? ProjectileMaxDistanceOverride : ProjectileCDO->GetMaxDistance();
	OutWidth = ProjectileCDO->GetCollisionRadius() * 2.f;
	return true;
}

void UEnemyProjectileGA::StartAttack()
{
	if (GetTimeBeforeAttack() > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyProjectileGA::FireProjectile, GetTimeBeforeAttack());
	}
	else
	{
		FireProjectile();
	}
}

void UEnemyProjectileGA::FireProjectile()
{
	EndWindup();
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
			Projectile->OverrideFlight(ProjectileSpeedOverride, ProjectileMaxDistanceOverride);
			Projectile->FinishSpawning(SpawnTransform);
		}
	}

	if (IsActive())
	{
		if (GetTimeAfterAttack() > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyProjectileGA::FinishAttack, GetTimeAfterAttack());
		}
		else
		{
			FinishAttack();
		}
	}
}
