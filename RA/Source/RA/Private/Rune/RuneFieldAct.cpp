#include "Rune/RuneFieldAct.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "TimerManager.h"

ARuneFieldAct::ARuneFieldAct() = default;

void ARuneFieldAct::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	CurrentRadius = GetValueAtStack(Radius);
	OnFieldSized(CurrentRadius);
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	PulseField();
	if (IsValid(this) && !IsActorBeingDestroyed() && PulseInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(PulseTimerHandle, this, &ARuneFieldAct::PulseField, PulseInterval, true);
	}
}

void ARuneFieldAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PulseTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARuneFieldAct::PulseField()
{
	if (CurrentRadius <= 0.f || !Effect)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectTypes(ECC_Pawn);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, ObjectTypes, FCollisionShape::MakeSphere(CurrentRadius));

	TSet<AActor*> PulsedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (!IsValid(this) || IsActorBeingDestroyed())
		{
			break;
		}

		AActor* Candidate = Overlap.GetActor();
		if (Candidate && !PulsedActors.Contains(Candidate))
		{
			PulsedActors.Add(Candidate);
			ApplyEffectToTarget(Effect, Candidate, {});
		}
	}
}
