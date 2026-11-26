#include "GAS/Ability/EnemyMeleeGA.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UEnemyMeleeGA::StartAttack()
{
	if (WindupTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyMeleeGA::PerformHit, WindupTime);
	}
	else
	{
		PerformHit();
	}
}

void UEnemyMeleeGA::PerformHit()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!IsValid(Avatar) || !World)
	{
		FinishAttack();
		return;
	}

	const FVector Direction = GetAttackDirection();
	const FVector Start = Avatar->GetActorLocation() + Direction * HitForwardOffset;
	const FVector End = Start + Direction * HitRange;
	const FCollisionObjectQueryParams ObjectParams(ECC_TO_BITFIELD(ECC_Pawn) | ECC_TO_BITFIELD(ECC_WorldDynamic));
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyMeleeHit), false, Avatar);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(HitRadius), QueryParams);

	if (bDrawDebugHit)
	{
		DrawDebugCapsule(World, (Start + End) * 0.5f, HitRange * 0.5f + HitRadius, HitRadius,
			FRotationMatrix::MakeFromZ(Direction).ToQuat(), Hits.IsEmpty() ? FColor::Green : FColor::Red);
	}

	for (const FHitResult& Hit : Hits)
	{
		if (!IsActive())
		{
			return;
		}
		ApplyHitToTarget(Hit.GetActor());
	}

	if (IsActive())
	{
		if (RecoveryTime > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyMeleeGA::FinishAttack, RecoveryTime);
		}
		else
		{
			FinishAttack();
		}
	}
}
