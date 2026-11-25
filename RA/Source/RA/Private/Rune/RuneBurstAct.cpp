#include "Rune/RuneBurstAct.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameplayEffect.h"

ARuneBurstAct::ARuneBurstAct() = default;

void ARuneBurstAct::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	SetLifeSpan(0.f);
	Burst();
	if (IsValid(this) && !IsActorBeingDestroyed())
	{
		if (DestroyDelay > 0.f)
		{
			SetLifeSpan(DestroyDelay);
		}
		else
		{
			Destroy();
		}
	}
}

void ARuneBurstAct::Burst()
{
	const float SearchRadius = GetValueAtStack(Radius);
	if (SearchRadius <= 0.f || !Effect)
	{
		return;
	}

	const FVector Center = GetActorLocation();
	FCollisionObjectQueryParams ObjectTypes(ECC_Pawn);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectTypes, FCollisionShape::MakeSphere(SearchRadius));

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(ConeHalfAngle));
	TArray<TWeakObjectPtr<AActor>> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsValidEffectTarget(Candidate) || RuneContext.AffectedActors.Contains(Candidate))
		{
			continue;
		}

		const FVector Direction = (Candidate->GetActorLocation() - Center).GetSafeNormal2D();
		if (ConeHalfAngle > 0.f && !Direction.IsNearlyZero() && FVector::DotProduct(Forward, Direction) < MinDot)
		{
			continue;
		}
		Targets.AddUnique(Candidate);
	}

	Targets.Sort([&Center](const TWeakObjectPtr<AActor>& Left, const TWeakObjectPtr<AActor>& Right)
	{
		return FVector::DistSquared(Center, Left->GetActorLocation()) < FVector::DistSquared(Center, Right->GetActorLocation());
	});

	const int32 TargetLimit = FMath::FloorToInt(GetValueAtStack(MaxTargets));
	const int32 NumTargets = TargetLimit > 0 ? FMath::Min(TargetLimit, Targets.Num()) : Targets.Num();
	for (int32 Index = 0; Index < NumTargets && IsValid(this) && !IsActorBeingDestroyed(); ++Index)
	{
		ApplyEffectToTarget(Effect, Targets[Index].Get(), {});
	}
}
