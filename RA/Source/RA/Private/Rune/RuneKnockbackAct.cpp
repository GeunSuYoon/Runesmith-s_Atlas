#include "Rune/RuneKnockbackAct.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/HitResult.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Character.h"

namespace
{
	/** 밀리는 중인 대상이 아직 살아 있는지. 넉백 도중에는 태그 조건(TargetTagRequirements)을 다시 보지 않는다. */
	bool IsPushedCharacterAlive(const ACharacter* Character)
	{
		if (!IsValid(Character) || Character->IsActorBeingDestroyed())
		{
			return false;
		}
		const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Character);
		return !ASC || !ASC->HasMatchingGameplayTag(RATags::State_Dead);
	}
}

ARuneKnockbackAct::ARuneKnockbackAct()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ARuneKnockbackAct::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ACharacter* Character = PushedCharacter.Get();
	if (bFinished || !IsPushedCharacterAlive(Character))
	{
		FinishKnockback();
		return;
	}

	const float StepTime = FMath::Min(DeltaSeconds, TotalDuration - ElapsedTime);
	const float StepDistance = FMath::Min(RemainingDistance, PushSpeed * StepTime);
	FHitResult Hit;
	Character->SetActorLocation(Character->GetActorLocation() + PushDirection * StepDistance, true, &Hit);
	if (bFinished || !IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	ElapsedTime += StepTime;
	RemainingDistance -= StepDistance;
	if (!IsPushedCharacterAlive(Character))
	{
		FinishKnockback();
	}
	else if (Hit.bBlockingHit)
	{
		HandleBlocked(Hit);
	}
	else if (RemainingDistance <= UE_KINDA_SMALL_NUMBER || ElapsedTime >= TotalDuration)
	{
		FinishKnockback();
	}
}

void ARuneKnockbackAct::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(RuneContext.TargetActor.Get());
	PushDirection = GetActorForwardVector().GetSafeNormal2D();
	RemainingDistance = GetValueAtStack(Distance);
	TotalDuration = GetValueAtStack(Duration);
	if (!IsValidEffectTarget(Character) || PushDirection.IsNearlyZero() || RemainingDistance <= 0.f || TotalDuration <= 0.f)
	{
		FinishKnockback();
		return;
	}

	PushSpeed = RemainingDistance / TotalDuration;
	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Character);
	if (!AttachToActor(Character, FAttachmentTransformRules::KeepWorldTransform))
	{
		FinishKnockback();
		return;
	}

	PushedCharacter = Character;
	TargetASC->AddLooseGameplayTag(RATags::Status_Knockback);
	if (IsValid(this) && !IsActorBeingDestroyed())
	{
		SetActorTickEnabled(true);
	}
}

void ARuneKnockbackAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bFinished = true;
	if (ACharacter* Character = PushedCharacter.Get())
	{
		PushedCharacter.Reset();
		if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Character))
		{
			TargetASC->RemoveLooseGameplayTag(RATags::Status_Knockback);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ARuneKnockbackAct::HandleBlocked(const FHitResult& Hit)
{
	ACharacter* Character = PushedCharacter.Get();
	if (ACharacter* HitCharacter = Cast<ACharacter>(Hit.GetActor()))
	{
		const int32 DepthLimit = FMath::FloorToInt(GetValueAtStack(MaxChainDepth));
		if (RuneContext.ChainDepth < DepthLimit && !RuneContext.AffectedActors.Contains(HitCharacter) && IsValidEffectTarget(HitCharacter))
		{
			FRuneEffectContext ChainContext = RuneContext;
			++ChainContext.ChainDepth;
			ChainContext.AffectedActors.AddUnique(Character);
			ChainContext.AffectedActors.AddUnique(HitCharacter);
			ChainContext.TargetActor = HitCharacter;

			ApplyEffectToTarget(PawnHitEffect, Character, {});
			ApplyEffectToTarget(PawnHitEffect, ChainContext.TargetActor.Get(), {});

			if (IsValid(this) && !IsActorBeingDestroyed() && IsValidEffectTarget(ChainContext.TargetActor.Get()))
			{
				UWorld* World = GetWorld();
				const FTransform Transform(PushDirection.Rotation(), HitCharacter->GetActorLocation());
				ARuneEffectAct* ChainedEffect = SpawnRuneEffect(World, GetClass(), Transform, ChainContext);
				if (ChainedEffect && IsValid(this) && !IsActorBeingDestroyed())
				{
					OnKnockbackChained(ChainContext.TargetActor.Get());
				}
			}
		}
	}
	else
	{
		const float* ContextMultiplier = RuneContext.SetByCallerMagnitudes.Find(RATags::SetByCaller_DamageMultiplier);
		const float DamageMultiplier = (ContextMultiplier ? *ContextMultiplier : 1.f) * GetValueAtStack(WallHitDamageMultiplier);
		ApplyEffectToTarget(WallHitEffect, Character, {{RATags::SetByCaller_DamageMultiplier, DamageMultiplier}});
		if (IsValid(this) && !IsActorBeingDestroyed())
		{
			OnKnockbackHitWall(Hit.ImpactPoint);
		}
	}

	FinishKnockback();
}

void ARuneKnockbackAct::FinishKnockback()
{
	if (!bFinished && IsValid(this) && !IsActorBeingDestroyed())
	{
		bFinished = true;
		SetActorTickEnabled(false);
		Destroy();
	}
}
