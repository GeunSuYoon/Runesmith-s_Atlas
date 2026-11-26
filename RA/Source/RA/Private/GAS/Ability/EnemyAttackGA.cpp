#include "GAS/Ability/EnemyAttackGA.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "TimerManager.h"

UEnemyAttackGA::UEnemyAttackGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AttackTags;
	AttackTags.AddTag(RATags::Ability_EnemyAttack);
	SetAssetTags(AttackTags);
	ActivationOwnedTags.AddTag(RATags::Ability_EnemyAttack);

	ActivationBlockedTags.AddTag(RATags::State_Staggered);
	ActivationBlockedTags.AddTag(RATags::Status_Stun);
	ActivationBlockedTags.AddTag(RATags::Status_Knockback);
	ActivationBlockedTags.AddTag(RATags::State_Dead);
}

bool UEnemyAttackGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	return World && LastEndTime + Cooldown <= World->GetTimeSeconds()
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UEnemyAttackGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AEnemyChar* Enemy = Cast<AEnemyChar>(ActorInfo->AvatarActor.Get());
	if (!IsValid(Enemy) || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!IsActive())
	{
		return;
	}

	HitActors.Reset();
	AttackDirection = Enemy->GetActorForwardVector().GetSafeNormal2D();
	if (const AActor* Target = GetAttackTarget(); IsValid(Target))
	{
		const FVector TargetDirection = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
		if (!TargetDirection.IsNearlyZero())
		{
			AttackDirection = TargetDirection;
		}
	}

	Enemy->SetActorRotation(AttackDirection.Rotation());
	if (AAIController* Controller = Cast<AAIController>(Enemy->GetController()))
	{
		Controller->ClearFocus(EAIFocusPriority::Gameplay);
	}

	if (UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance(); AnimInstance && AttackMontage)
	{
		AnimInstance->Montage_Play(AttackMontage);
	}

	if (IsActive())
	{
		OnAttackStarted();
	}
	if (IsActive())
	{
		StartAttack();
	}
}

void UEnemyAttackGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimer);
		LastEndTime = World->GetTimeSeconds();
	}

	if (UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
		bStopMontageOnEnd && AttackMontage && AnimInstance && AnimInstance->Montage_IsPlaying(AttackMontage))
	{
		AnimInstance->Montage_Stop(AttackMontage->BlendOut.GetBlendTime(), AttackMontage);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyAttackGA::FinishAttack()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

bool UEnemyAttackGA::ApplyHitToTarget(AActor* Target)
{
	if (!IsValid(Target))
	{
		return false;
	}

	const TWeakObjectPtr<AActor> HitActor(Target);
	if (HitActors.Contains(HitActor))
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!IsValid(SourceASC) || !RACombat::IsValidAttackTarget(SourceASC, TargetASC))
	{
		return false;
	}

	HitActors.Add(HitActor);
	const int32 AbilityLevel = GetAbilityLevel();

	if (DamageEffect)
	{
		const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(DamageEffect, AbilityLevel);
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(RATags::SetByCaller_DamageMultiplier, DamageMultiplier);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
		}
	}

	const auto ApplyEffects = [this, SourceASC, AbilityLevel](const TArray<FEnemyAttackEffect>& Effects,
		UAbilitySystemComponent* Recipient)
	{
		for (const FEnemyAttackEffect& Entry : Effects)
		{
			if (!Entry.Effect || !IsValid(SourceASC) || !IsValid(Recipient))
			{
				continue;
			}

			const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Entry.Effect, AbilityLevel);
			if (Spec.IsValid())
			{
				for (const TPair<FGameplayTag, float>& Magnitude : Entry.SetByCallerMagnitudes)
				{
					Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
				}
				SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), Recipient);
			}
		}
	};

	ApplyEffects(TargetEffects, TargetASC);
	ApplyEffects(SelfEffectsOnHit, SourceASC);
	OnAttackHit(Target);
	return true;
}

AActor* UEnemyAttackGA::GetAttackTarget() const
{
	const AEnemyChar* Enemy = Cast<AEnemyChar>(GetAvatarActorFromActorInfo());
	return Enemy ? Enemy->GetCombatTarget() : nullptr;
}
