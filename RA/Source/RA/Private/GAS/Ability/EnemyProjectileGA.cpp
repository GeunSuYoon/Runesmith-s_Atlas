#include "GAS/Ability/EnemyProjectileGA.h"

#include "Data/EnemyDataRow.h"
#include "Enemy/EnemyProjectileAct.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "RA.h"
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
	// 투사체 구(반지름 R)가 발사 위치(SpawnForwardOffset)부터 최대 거리까지 쓸고 지나가는 범위. 발사도 같은 위치·방향에서 한다.
	const float Radius = ProjectileCDO->GetCollisionRadius();
	OutStart = SpawnForwardOffset - Radius;
	OutLength = GetFlightDistance() + Radius * 2.f;
	OutWidth = Radius * 2.f;
	return true;
}

float UEnemyProjectileGA::GetFlightDistance() const
{
	const AEnemyProjectileAct* ProjectileCDO = ProjectileClass ? ProjectileClass->GetDefaultObject<AEnemyProjectileAct>() : nullptr;
	if (ProjectileMaxDistanceOverride > 0.f)
	{
		return ProjectileMaxDistanceOverride;
	}
	return ProjectileCDO ? ProjectileCDO->GetMaxDistance() : 0.f;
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
		// 발사는 조준을 고정한 위치·방향(경로 표시와 같은 값)에서 한다.
		const FVector Direction = GetAttackDirection();
		const FVector Location = GetAttackOrigin() + Direction * SpawnForwardOffset + FVector::UpVector * SpawnHeight;
		const FTransform SpawnTransform(Direction.Rotation(), Location);
		const float ProjectileRadius = ProjectileClass->GetDefaultObject<AEnemyProjectileAct>()->GetCollisionRadius();
		UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s %s projectile fired: reach %.0f (start %.0f, flight %.0f, width %.0f) / telegraph %.0f, drift %.0f"),
			*Avatar->GetName(), *GetName(), GetFlightDistance() + ProjectileRadius * 2.f, SpawnForwardOffset - ProjectileRadius,
			GetFlightDistance(), ProjectileRadius * 2.f, GetLockedAttackLength(), GetDriftFromAttackOrigin());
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
