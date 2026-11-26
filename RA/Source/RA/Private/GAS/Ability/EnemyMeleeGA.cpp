#include "GAS/Ability/EnemyMeleeGA.h"

#include "Data/EnemyDataRow.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UEnemyMeleeGA::ApplyEnemyData(const FEnemyDataRow& Data)
{
	Super::ApplyEnemyData(Data);
	HitRange = Data.MeleeHitRange;
	HitRadius = Data.MeleeHitRadius;
}

bool UEnemyMeleeGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	// 구 스윕 범위(시작점 앞뒤로 반지름만큼 더한 캡슐)를 직사각형으로 그린다.
	OutStart = FMath::Max(HitForwardOffset - HitRadius, 0.f);
	OutLength = HitForwardOffset + HitRange + HitRadius - OutStart;
	OutWidth = HitRadius * 2.f;
	return true;
}

void UEnemyMeleeGA::StartAttack()
{
	if (GetTimeBeforeAttack() > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyMeleeGA::PerformHit, GetTimeBeforeAttack());
	}
	else
	{
		PerformHit();
	}
}

void UEnemyMeleeGA::PerformHit()
{
	EndWindup();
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
		if (GetTimeAfterAttack() > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyMeleeGA::FinishAttack, GetTimeAfterAttack());
		}
		else
		{
			FinishAttack();
		}
	}
}
