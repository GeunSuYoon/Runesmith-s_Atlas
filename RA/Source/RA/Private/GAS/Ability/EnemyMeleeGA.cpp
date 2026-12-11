#include "GAS/Ability/EnemyMeleeGA.h"

#include "Data/EnemyDataRow.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "RA.h"
#include "TimerManager.h"

void UEnemyMeleeGA::ApplyEnemyData(const FEnemyDataRow& Data)
{
	Super::ApplyEnemyData(Data);
	HitRange = Data.MeleeHitRange;
	HitRadius = Data.MeleeHitRadius;
}

bool UEnemyMeleeGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	// 구 스윕이 쓸고 지나가는 범위(시작 구의 뒤쪽 끝 ~ 끝 구의 앞쪽 끝)를 직사각형으로 그린다. 판정과 같은 값이다.
	OutStart = HitForwardOffset - HitRadius;
	OutLength = HitRange + HitRadius * 2.f;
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

	// 판정은 조준을 고정한 위치·방향(경로 표시와 같은 값)에서 한다.
	const FVector Direction = GetAttackDirection();
	const FVector Start = GetAttackOrigin() + Direction * HitForwardOffset;
	const FVector End = Start + Direction * HitRange;
	const FCollisionObjectQueryParams ObjectParams(ECC_TO_BITFIELD(ECC_Pawn) | ECC_TO_BITFIELD(ECC_WorldDynamic));
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyMeleeHit), false, Avatar);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(HitRadius), QueryParams);
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s %s melee hit: reach %.0f (start %.0f, width %.0f) / telegraph %.0f, drift %.0f, overlaps %d"),
		*Avatar->GetName(), *GetName(), HitRange + HitRadius * 2.f, HitForwardOffset - HitRadius, HitRadius * 2.f,
		GetLockedAttackLength(), GetDriftFromAttackOrigin(), Hits.Num());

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
