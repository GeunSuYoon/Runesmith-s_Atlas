#include "Rune/RuneEffectAct.h"
#include "Framework/RAProfiling.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Algo/Count.h"
#include "Components/SceneComponent.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffect.h"
#include "Subsystem/FeedbackSubsys.h"

ARuneEffectAct::ARuneEffectAct()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

ARuneEffectAct* ARuneEffectAct::SpawnRuneEffect(UWorld* World, TSubclassOf<ARuneEffectAct> EffectClass, const FTransform& Transform, const FRuneEffectContext& Context)
{
	RA_PROFILE_SCOPE(RA_SpawnRuneEffect);
	UAbilitySystemComponent* SourceASC = Context.SourceASC.Get();
	if (!World || !EffectClass || EffectClass->HasAnyClassFlags(CLASS_Abstract) || !SourceASC)
	{
		return nullptr;
	}

	// Insertion order distinguishes effects spawned in the same frame.
	static TArray<TWeakObjectPtr<ARuneEffectAct>> SpawnedEffects;
	SpawnedEffects.RemoveAll([](const TWeakObjectPtr<ARuneEffectAct>& Effect)
	{
		return !Effect.IsValid() || Effect->IsActorBeingDestroyed();
	});

	const ARuneEffectAct* Defaults = EffectClass.GetDefaultObject();
	const FString ContextString = EffectClass->GetPathName();
	const int32 InstanceLimit = FMath::FloorToInt(Defaults->MaxInstancesPerSource.GetValueAtLevel(Context.Stack, &ContextString));
	if (InstanceLimit > 0)
	{
		const auto MatchesSourceAndClass = [World, EffectClass, &Context](const TWeakObjectPtr<ARuneEffectAct>& Effect)
		{
			const ARuneEffectAct* Actor = Effect.Get();
			return Actor && !Actor->IsActorBeingDestroyed() && Actor->GetWorld() == World
				&& Actor->GetClass() == EffectClass && Actor->RuneContext.SourceASC == Context.SourceASC;
		};

		const TArray<TWeakObjectPtr<ARuneEffectAct>> MatchingEffects = SpawnedEffects.FilterByPredicate(MatchesSourceAndClass);
		const int32 NumToRemove = MatchingEffects.Num() - InstanceLimit + 1;
		for (int32 Index = 0; Index < NumToRemove; ++Index)
		{
			if (ARuneEffectAct* Oldest = MatchingEffects[Index].Get())
			{
				Oldest->Destroy();
			}
		}

		// EndPlay callbacks can fill a slot while the old effects are being removed.
		if (NumToRemove > 0 && Algo::CountIf(SpawnedEffects, MatchesSourceAndClass) >= static_cast<SIZE_T>(InstanceLimit))
		{
			return nullptr;
		}
	}

	SourceASC = Context.SourceASC.Get();
	if (!SourceASC)
	{
		return nullptr;
	}

	AActor* Avatar = SourceASC->GetAvatarActor();
	ARuneEffectAct* Spawned = World->SpawnActorDeferred<ARuneEffectAct>(
		EffectClass, Transform, Avatar, Cast<APawn>(Avatar), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Spawned)
	{
		Spawned->InitializeRuneEffect(Context);
		SpawnedEffects.Add(Spawned);
		Spawned->FinishSpawning(Transform, false, nullptr, ESpawnActorScaleMethod::MultiplyWithRoot);
	}
	return IsValid(Spawned) && !Spawned->IsActorBeingDestroyed() ? Spawned : nullptr;
}

void ARuneEffectAct::InitializeRuneEffect(const FRuneEffectContext& InContext)
{
	RuneContext = InContext;
}

float ARuneEffectAct::GetValueAtStack(const FScalableFloat& Value) const
{
	const FString ContextString = GetClass()->GetPathName();
	return Value.GetValueAtLevel(RuneContext.Stack, &ContextString);
}

void ARuneEffectAct::BeginPlay()
{
	Super::BeginPlay();
	if (IsActorBeingDestroyed())
	{
		return;
	}

	const float LifeSpan = GetValueAtStack(EffectLifeSpan);
	if (LifeSpan > 0.f)
	{
		SetLifeSpan(LifeSpan);
	}
	UFeedbackSubsys::Play(this, StartFeedback, GetActorLocation(), GetActorRotation());
	OnRuneEffectStarted();
}

bool ARuneEffectAct::IsValidEffectTarget(const AActor* Candidate) const
{
	const UAbilitySystemComponent* SourceASC = RuneContext.SourceASC.Get();
	if (!SourceASC || !IsValid(Candidate) || Candidate->IsActorBeingDestroyed() || Candidate == SourceASC->GetAvatarActor())
	{
		return false;
	}

	const UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Candidate);
	if (!IsValid(TargetASC) || TargetASC->HasMatchingGameplayTag(RATags::State_Dead))
	{
		return false;
	}

	FGameplayTagContainer TargetTags;
	TargetASC->GetOwnedGameplayTags(TargetTags);
	return TargetTagRequirements.RequirementsMet(TargetTags);
}

bool ARuneEffectAct::ApplyEffectToTarget(TSubclassOf<UGameplayEffect> Effect, AActor* Target, const TMap<FGameplayTag, float>& ExtraSetByCaller) const
{
	if (!Effect || !IsValidEffectTarget(Target))
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = RuneContext.SourceASC.Get();
	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
	EffectContext.AddInstigator(SourceASC->GetAvatarActor(), const_cast<ARuneEffectAct*>(this));
	EffectContext.AddSourceObject(RuneContext.Rune.Get());
	const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(Effect, RuneContext.Stack, EffectContext);
	if (!Spec.IsValid())
	{
		return false;
	}

	for (const TPair<FGameplayTag, float>& Magnitude : RuneContext.SetByCallerMagnitudes)
	{
		Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
	}
	for (const TPair<FGameplayTag, float>& Magnitude : ExtraSetByCaller)
	{
		Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
	}

	const FActiveGameplayEffectHandle Applied = SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
	if (!Applied.WasSuccessfullyApplied())
	{
		return false;
	}

	if (IsValid(this) && !IsActorBeingDestroyed())
	{
		UFeedbackSubsys::Play(this, ApplyFeedback, Target->GetActorLocation(), GetActorRotation());
		// The existing Blueprint event is non-const.
		const_cast<ARuneEffectAct*>(this)->OnRuneEffectApplied(Target);
	}
	return true;
}
