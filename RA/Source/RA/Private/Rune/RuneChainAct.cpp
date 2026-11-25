#include "Rune/RuneChainAct.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "TimerManager.h"

ARuneChainAct::ARuneChainAct() = default;

void ARuneChainAct::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	TargetLimit = FMath::FloorToInt(GetValueAtStack(MaxTargets));
	if (AActor* StartTarget = RuneContext.TargetActor.Get())
	{
		SetActorLocation(StartTarget->GetActorLocation());
		RuneContext.AffectedActors.AddUnique(StartTarget);
	}
	LastLinkedActor = RuneContext.TargetActor;

	if (IsValid(this) && !IsActorBeingDestroyed())
	{
		ChainNext();
	}
}

void ARuneChainAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(LinkTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARuneChainAct::ChainNext()
{
	const float SearchRadius = GetValueAtStack(Radius);
	while (LinkedCount < TargetLimit && SearchRadius > 0.f && Effect)
	{
		AActor* FromActor = bHopFromLastTarget ? LastLinkedActor.Get() : RuneContext.TargetActor.Get();
		const FVector Center = bHopFromLastTarget && FromActor ? FromActor->GetActorLocation() : GetActorLocation();

		TArray<FOverlapResult> Overlaps;
		GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
			FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(SearchRadius));

		AActor* ClosestTarget = nullptr;
		double ClosestDistanceSquared = TNumericLimits<double>::Max();
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Candidate = Overlap.GetActor();
			if (!IsValidEffectTarget(Candidate) || RuneContext.AffectedActors.Contains(Candidate))
			{
				continue;
			}

			const double DistanceSquared = FVector::DistSquared(Center, Candidate->GetActorLocation());
			if (DistanceSquared < ClosestDistanceSquared)
			{
				ClosestTarget = Candidate;
				ClosestDistanceSquared = DistanceSquared;
			}
		}

		if (!ClosestTarget)
		{
			break;
		}

		RuneContext.AffectedActors.Add(ClosestTarget);
		LastLinkedActor = ClosestTarget;
		++LinkedCount;

		const TWeakObjectPtr<AActor> LinkSource = FromActor ? FromActor : this;
		ApplyEffectToTarget(Effect, ClosestTarget, {});
		if (!IsValid(this) || IsActorBeingDestroyed())
		{
			return;
		}

		OnChainLink(LinkSource.IsValid() ? LinkSource.Get() : this, LastLinkedActor.Get());
		if (!IsValid(this) || IsActorBeingDestroyed())
		{
			return;
		}

		if (LinkInterval > 0.f && LinkedCount < TargetLimit)
		{
			GetWorldTimerManager().SetTimer(LinkTimerHandle, this, &ARuneChainAct::ChainNext, LinkInterval);
			return;
		}
	}

	if (DestroyDelay > 0.f)
	{
		const float RemainingLifeSpan = GetLifeSpan();
		SetLifeSpan(RemainingLifeSpan > 0.f ? FMath::Min(RemainingLifeSpan, DestroyDelay) : DestroyDelay);
	}
	else
	{
		Destroy();
	}
}
