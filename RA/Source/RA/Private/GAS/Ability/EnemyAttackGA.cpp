#include "GAS/Ability/EnemyAttackGA.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Data/EnemyDataRow.h"
#include "Enemy/EnemyChar.h"
#include "Enemy/EnemyTelegraphAct.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "RA.h"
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
	ActivationBlockedTags.AddTag(RATags::State_HitRecovery);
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

	if (const FEnemyDataRow* Data = Enemy->GetEnemyData())
	{
		ApplyEnemyData(*Data);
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

	PlayingMontage = nullptr;
	if (AttackMontage)
	{
		if (AttackAnimDelay > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(AnimTimer, this, &UEnemyAttackGA::PlayAttackAnimation, AttackAnimDelay);
		}
		else
		{
			PlayAttackAnimation();
		}
	}

	StartWindupBackstep();
	ShowTelegraph();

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

	StopWindupBackstep();
	HideTelegraph();
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s %s end%s"), *GetNameSafe(GetAvatarActorFromActorInfo()), *GetName(),
		bWasCancelled ? TEXT(" (cancelled)") : TEXT(""));

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimer);
		World->GetTimerManager().ClearTimer(AnimTimer);
		LastEndTime = World->GetTimeSeconds();
	}

	if (UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
		bStopMontageOnEnd && PlayingMontage && AnimInstance && AnimInstance->Montage_IsPlaying(PlayingMontage))
	{
		AnimInstance->Montage_Stop(PlayingMontage->BlendOut.GetBlendTime(), PlayingMontage);
	}
	PlayingMontage = nullptr;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyAttackGA::SetAttackDirection(const FVector& NewDirection)
{
	const FVector Direction = NewDirection.GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		return;
	}
	AttackDirection = Direction;
	if (AActor* Avatar = GetAvatarActorFromActorInfo())
	{
		Avatar->SetActorRotation(AttackDirection.Rotation());
		if (AController* Controller = Cast<APawn>(Avatar) ? Cast<APawn>(Avatar)->GetController() : nullptr)
		{
			Controller->SetControlRotation(AttackDirection.Rotation());
		}
	}
}

void UEnemyAttackGA::StartWindupBackstep()
{
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	const AActor* Target = GetAttackTarget();
	const float TargetDistance = Avatar && IsValid(Target)
		? FVector::Dist2D(Avatar->GetActorLocation(), Target->GetActorLocation()) : -1.f;
	float Backstep = 0.f;
	if (Avatar && WindupTime > 0.f)
	{
		const bool bClose = TargetDistance >= 0.f && TargetDistance < MinAttackStartDistance;
		Backstep = FMath::Clamp(WindupBackstepDistance + (bClose ? CloseBackstepDistance : 0.f), 0.f, MaxWindupBackstep);
	}
	PlannedBackstep = Backstep;
	const float StepTime = BackstepTime > 0.f ? FMath::Min(BackstepTime, WindupTime) : WindupTime;
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s %s start: dist %.0f, windup %.2f, backstep %.0f"), *GetNameSafe(Avatar), *GetName(),
		TargetDistance, WindupTime, Backstep);
	if (Backstep <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// 목표에서 자신 쪽으로(목표에게서 멀어지는 방향) 물러나며 목표를 바라본다. 목표가 없으면 공격 방향 반대.
	FVector Away = IsValid(Target) ? (Avatar->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (Away.IsNearlyZero())
	{
		Away = -AttackDirection;
	}
	else
	{
		SetAttackDirection(-Away);
	}

	UCharacterMovementComponent* Movement = Avatar->GetCharacterMovement();
	Movement->StopMovementImmediately();
	TSharedPtr<FRootMotionSource_ConstantForce> Backward = MakeShared<FRootMotionSource_ConstantForce>();
	Backward->InstanceName = TEXT("EnemyWindupBackstep");
	Backward->AccumulateMode = ERootMotionAccumulateMode::Override;
	Backward->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Backward->Force = Away * (Backstep / StepTime);
	Backward->Duration = StepTime;
	Backward->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Backward->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	BackstepSourceId = Movement->ApplyRootMotionSource(Backward);
}

void UEnemyAttackGA::StopWindupBackstep()
{
	if (BackstepSourceId == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		return;
	}
	if (const ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->RemoveRootMotionSourceByID(BackstepSourceId);
		}
	}
	BackstepSourceId = static_cast<uint16>(ERootMotionSourceID::Invalid);
}

void UEnemyAttackGA::ApplyEnemyData(const FEnemyDataRow& Data)
{
	DamageMultiplier = Data.DamageMultiplier;
	WindupTime = Data.WindupTime;
	PreAttackDelay = Data.PreAttackDelay;
	RecoveryTime = Data.RecoveryTime;
	PostAttackDelay = Data.PostAttackDelay;
	Cooldown = Data.Cooldown;
	WindupBackstepDistance = Data.WindupBackstepDistance;
	MinAttackStartDistance = Data.MinAttackStartDistance;
	CloseBackstepDistance = Data.CloseBackstepDistance;
	MaxWindupBackstep = Data.MaxWindupBackstep;
	BackstepTime = Data.BackstepTime;
	AttackAnimDelay = Data.AttackAnimDelay;
	AttackAnimPlayRate = Data.AttackAnimPlayRate;
}

void UEnemyAttackGA::ShowTelegraph()
{
	HideTelegraph();
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	float Start = 0.f;
	float Length = 0.f;
	float Width = 0.f;
	if (!TelegraphClass || !Avatar || !GetTelegraphShape(Start, Length, Width) || Length <= 0.f)
	{
		return;
	}

	const float HalfHeight = Avatar->GetCapsuleComponent() ? Avatar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	const FTransform SpawnTransform(Avatar->GetActorRotation(), Avatar->GetActorLocation() - FVector(0.f, 0.f, HalfHeight));
	FActorSpawnParameters Params;
	Params.Owner = Avatar;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Telegraph = GetWorld()->SpawnActor<AEnemyTelegraphAct>(TelegraphClass, SpawnTransform, Params);
	if (Telegraph)
	{
		Telegraph->AttachToActor(Avatar, FAttachmentTransformRules::KeepWorldTransform);
		Telegraph->SetShape(Start, Length, Width, GetTimeBeforeAttack());
	}
}

void UEnemyAttackGA::HideTelegraph()
{
	if (Telegraph)
	{
		Telegraph->Destroy();
		Telegraph = nullptr;
	}
}

void UEnemyAttackGA::EndWindup()
{
	if (!KeepTelegraphAfterWindup())
	{
		HideTelegraph();
	}
	StopWindupBackstep();
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	if (const AActor* Target = GetAttackTarget(); bReaimAfterWindup && Avatar && IsValid(Target))
	{
		SetAttackDirection(Target->GetActorLocation() - Avatar->GetActorLocation());
	}
}

void UEnemyAttackGA::PlayAttackAnimation()
{
	UAnimInstance* AnimInstance = IsActive() && CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	if (!AnimInstance || !AttackMontage)
	{
		return;
	}

	if (UAnimMontage* Montage = Cast<UAnimMontage>(AttackMontage))
	{
		if (AnimInstance->Montage_Play(Montage, AttackAnimPlayRate) > 0.f)
		{
			PlayingMontage = Montage;
		}
	}
	else
	{
		PlayingMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(AttackMontage, AttackAnimSlot, 0.1f, 0.2f, AttackAnimPlayRate);
	}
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

	// 회피·피격 후 무적인 대상은 맞지 않은 것으로 본다(UStatDamageEC와 같은 태그). 감속·흡수 효과도 걸지 않고,
	// 명중 기록에도 넣지 않아 회피가 끝난 뒤에는 같은 공격에 다시 맞을 수 있다.
	if (TargetASC->HasMatchingGameplayTag(RATags::State_Dodging) || TargetASC->HasMatchingGameplayTag(RATags::State_Invincible))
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
