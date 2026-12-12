#include "GAS/Ability/ComboAttackGA.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/CombatChar.h"
#include "Data/WeaponDefinitionDA.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Enemy/EnemyTelegraphAct.h"
#include "Engine/World.h"
#include "Subsystem/EnemyTelegraphSubsys.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "Player/PlayerChar.h"
#include "Subsystem/FeedbackSubsys.h"
#include "Subsystem/HitStopSubsys.h"

namespace
{
	void StartComboStepDash(UGameplayAbility* Ability, ACharacter* Character, const FWeaponComboStep& Step,
		TWeakObjectPtr<UAbilityTask_ApplyRootMotionConstantForce>& DashTask)
	{
		if (!Character || !Character->GetCharacterMovement() || Step.DashDistance <= 0.f || Step.DashDuration <= 0.f)
		{
			return;
		}

		if (UAbilityTask_ApplyRootMotionConstantForce* PreviousTask = DashTask.Get())
		{
			PreviousTask->EndTask();
		}

		UAbilityTask_ApplyRootMotionConstantForce* Task = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
			Ability, TEXT("ComboStepDash"), Character->GetActorForwardVector().GetSafeNormal2D(),
			Step.DashDistance / Step.DashDuration, Step.DashDuration, false, nullptr,
			ERootMotionFinishVelocityMode::ClampVelocity, FVector::ZeroVector,
			Character->GetCharacterMovement()->GetMaxSpeed(), false);
		DashTask = Task;
		Task->ReadyForActivation();
	}
}

UComboAttackGA::UComboAttackGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(RATags::Ability_Combo);
	SetAssetTags(AssetTags);

	// 진행 중에는 소유자에게 Ability.Combo 태그를 붙여, 컨트롤러가 "새로 시작"과 "다음 타 예약"을 구분하게 한다.
	ActivationOwnedTags.AddTag(RATags::Ability_Combo);

	ActivationBlockedTags.AddTag(RATags::State_Dead);
	ActivationBlockedTags.AddTag(RATags::State_Dodging);
	ActivationBlockedTags.AddTag(RATags::Status_Stun);

	HitObjectTypes.Add(ECC_Pawn);
	HitObjectTypes.Add(ECC_WorldDynamic);
}

const UWeaponDefinitionDA* UComboAttackGA::GetWeapon() const
{
	const ACombatChar* Char = Cast<ACombatChar>(GetAvatarActorFromActorInfo());
	return Char ? Char->GetEquippedWeapon() : nullptr;
}

bool UComboAttackGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const ACombatChar* Char = ActorInfo ? Cast<ACombatChar>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UWeaponDefinitionDA* Weapon = Char ? Char->GetEquippedWeapon() : nullptr;
	return Weapon && Weapon->HasPlayableCombo();
}

void UComboAttackGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const UWeaponDefinitionDA* Weapon = GetWeapon();
	CurrentStepIndex = 0;
	bNextStepQueued = false;
	bStepNextWindowOpen = false;
	bStepAnimMode = Weapon->UsesStepAnimations();

	if (bStepAnimMode)
	{
		UAbilityTask_WaitGameplayEvent* StepInputTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, RATags::Event_Input_Attack);
		StepInputTask->EventReceived.AddDynamic(this, &UComboAttackGA::OnAttackInput);
		StepInputTask->ReadyForActivation();

		LockAim();
		if (!Weapon->bApplyRootMotion)
		{
			SuppressRootMotion();
		}
		PlayStepAnimation();
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, NAME_None, Weapon->ComboMontage, 1.f, Weapon->Steps[0].SectionName);
	MontageTask->OnCompleted.AddDynamic(this, &UComboAttackGA::OnMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &UComboAttackGA::OnMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &UComboAttackGA::OnMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &UComboAttackGA::OnMontageFinished);

	UAbilityTask_WaitGameplayEvent* InputTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, RATags::Event_Input_Attack);
	InputTask->EventReceived.AddDynamic(this, &UComboAttackGA::OnAttackInput);

	UAbilityTask_WaitGameplayEvent* HitTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, RATags::Event_Combo_Hit);
	HitTask->EventReceived.AddDynamic(this, &UComboAttackGA::OnComboHit);

	UAbilityTask_WaitGameplayEvent* NextTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, RATags::Event_Combo_Next);
	NextTask->EventReceived.AddDynamic(this, &UComboAttackGA::OnComboNext);

	InputTask->ReadyForActivation();
	HitTask->ReadyForActivation();
	NextTask->ReadyForActivation();
	MontageTask->ReadyForActivation();
	if (IsActive())
	{
		const FWeaponComboStep& Step = Weapon->Steps[CurrentStepIndex];
		ApplyStepPlayRate(Step);
		LockAim();
		if (!Weapon->bApplyRootMotion)
		{
			SuppressRootMotion();
		}
		StartComboStepDash(this, Cast<ACharacter>(GetAvatarActorFromActorInfo()), Step, StepDashTask);
		ShowAttackRange(Step);
	}
}

void UComboAttackGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UnlockAim();
	RestoreRootMotion();
	HideAttackRange();
	ClearStepTimers();
	StepMontage = nullptr;
	StepMontageTask.Reset();
	bStepNextWindowOpen = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UComboAttackGA::SuppressRootMotion()
{
	UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	if (!AnimInstance || bRootMotionSuppressed)
	{
		return;
	}
	PreviousRootMotionMode = AnimInstance->RootMotionMode;
	AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	bRootMotionSuppressed = true;
}

void UComboAttackGA::RestoreRootMotion()
{
	if (!bRootMotionSuppressed)
	{
		return;
	}
	if (UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr)
	{
		AnimInstance->SetRootMotionMode(PreviousRootMotionMode);
	}
	bRootMotionSuppressed = false;
}

void UComboAttackGA::LockAim()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!bAimLocked && ASC)
	{
		ASC->AddLooseGameplayTag(RATags::State_AimLocked);
		bAimLocked = true;
	}
}

void UComboAttackGA::UnlockAim()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (bAimLocked && ASC)
	{
		ASC->RemoveLooseGameplayTag(RATags::State_AimLocked);
	}
	bAimLocked = false;
}

void UComboAttackGA::OnMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UComboAttackGA::OnAttackInput(FGameplayEventData Payload)
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (Weapon && Weapon->Steps.IsValidIndex(CurrentStepIndex + 1))
	{
		// 타별 애니메이션: 다음 타 시각이 이미 지났으면 기다리지 않고 바로 잇는다.
		if (bStepAnimMode && bStepNextWindowOpen)
		{
			AdvanceToNextStep(Payload.EventMagnitude);
			return;
		}
		bNextStepQueued = true;
		QueuedAimYaw = Payload.EventMagnitude;
	}
}

void UComboAttackGA::OnComboHit(FGameplayEventData Payload)
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (Weapon && Weapon->Steps.IsValidIndex(CurrentStepIndex))
	{
		PerformHit(Weapon->Steps[CurrentStepIndex]);
	}
}

void UComboAttackGA::OnComboNext(FGameplayEventData Payload)
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (!Weapon)
	{
		return;
	}

	if (bNextStepQueued && Weapon->Steps.IsValidIndex(CurrentStepIndex + 1))
	{
		bNextStepQueued = false;
		++CurrentStepIndex;
		if (AActor* Avatar = GetAvatarActorFromActorInfo())
		{
			Avatar->SetActorRotation(FRotator(0.f, QueuedAimYaw, 0.f));
		}
		const FWeaponComboStep& Step = Weapon->Steps[CurrentStepIndex];
		MontageJumpToSection(Step.SectionName);
		ApplyStepPlayRate(Step);
		StartComboStepDash(this, Cast<ACharacter>(GetAvatarActorFromActorInfo()), Step, StepDashTask);
		ShowAttackRange(Step);
		return;
	}

	// 예약이 없으면 몽타주 섹션이 다음 섹션으로 이어지지 않게 끊는다. (현재 섹션이 끝나면 몽타주 종료)
	if (UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr)
	{
		const FName CurrentSection = Weapon->Steps[CurrentStepIndex].SectionName;
		AnimInstance->Montage_SetNextSection(CurrentSection, NAME_None, Weapon->ComboMontage);
	}
}

void UComboAttackGA::PerformHit(const FWeaponComboStep& Step)
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (!Avatar || !SourceASC || !Weapon || !Weapon->DamageEffect)
	{
		return;
	}

	const FVector Forward = Avatar->GetActorForwardVector();
	const FVector Start = Avatar->GetActorLocation() + Forward * Step.HitForwardOffset;
	const FVector End = Start + Forward * Step.HitRange;

	FCollisionObjectQueryParams ObjectParams;
	for (const TEnumAsByte<ECollisionChannel> ObjectType : HitObjectTypes)
	{
		ObjectParams.AddObjectTypesToQuery(ObjectType);
	}
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ComboAttackHit), false, Avatar);

	TArray<FHitResult> Hits;
	Avatar->GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Step.HitRadius), QueryParams);

	// 판정이 끝났으니 공격 범위 표시는 잠깐 남겼다가 지운다.
	if (AttackRange)
	{
		if (AttackRangeLingerTime > 0.f)
		{
			Avatar->GetWorld()->GetTimerManager().SetTimer(AttackRangeTimer, this, &UComboAttackGA::HideAttackRange, AttackRangeLingerTime);
		}
		else
		{
			HideAttackRange();
		}
	}

	PlaySwingFeedback(Step);

	if (bDrawDebugHit)
	{
		DrawDebugCapsule(Avatar->GetWorld(), (Start + End) * 0.5f, Step.HitRange * 0.5f + Step.HitRadius, Step.HitRadius,
			FRotationMatrix::MakeFromZ(Forward).ToQuat(), Hits.Num() > 0 ? FColor::Red : FColor::Green, false, DebugDrawDuration);
	}

	const FGameplayTag RuneHookTag = Step.bIsFinisher ? RATags::Event_Rune_ComboFinisherHit : RATags::Event_Rune_BasicHit;
	TSet<AActor*> AlreadyHit;
	TOptional<FVector> FirstCombatantLocation;

	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!Target || Target == Avatar || AlreadyHit.Contains(Target))
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		if (!RACombat::IsValidAttackTarget(SourceASC, TargetASC, bIgnoreSameTeam))
		{
			continue;
		}
		AlreadyHit.Add(Target);
		// 진영이 있는 대상(적)에 맞았을 때만 타격감·타격 이펙트를 준다. 금 간 벽 같은 진영 없는 대상은 제외(벽은 자기 이펙트를 가진다, 2026-12-03).
		const bool bTargetIsCombatant = TargetASC->HasMatchingGameplayTag(RATags::Team_Enemy) || TargetASC->HasMatchingGameplayTag(RATags::Team_Player);
		if (!FirstCombatantLocation.IsSet() && bTargetIsCombatant)
		{
			FirstCombatantLocation = Target->GetActorLocation();
		}

		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Weapon->DamageEffect, GetAbilityLevel());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(RATags::SetByCaller_DamageMultiplier, Step.DamageMultiplier);
			Spec.Data->SetSetByCallerMagnitude(RATags::SetByCaller_PushScale, Step.PushScale);
			if (Step.bIsFinisher)
			{
				Spec.Data->AddDynamicAssetTag(RATags::Effect_Hit_Finisher);
			}
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
			if (bTargetIsCombatant)
			{
				UFeedbackSubsys::Play(Avatar, Step.HitFeedback, Target->GetActorLocation(), Avatar->GetActorRotation());
			}

			if (Step.bIsFinisher && IsValid(Target))
			{
				FGameplayEventData FinisherPayload;
				FinisherPayload.EventTag = RATags::Event_Hit_Finisher;
				FinisherPayload.Instigator = Avatar;
				FinisherPayload.Target = Target;
				UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, RATags::Event_Hit_Finisher, FinisherPayload);
			}
		}

		FGameplayEventData HookPayload;
		HookPayload.EventTag = RuneHookTag;
		HookPayload.Instigator = Avatar;
		HookPayload.Target = Target;
		HookPayload.EventMagnitude = Step.DamageMultiplier;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Avatar, RuneHookTag, HookPayload);
	}

	// 타격감: 휘두름당 한 번.
	if (FirstCombatantLocation.IsSet() && IsValid(Avatar))
	{
		UFeedbackSubsys::Play(Avatar, Step.ImpactFeedback, FirstCombatantLocation.GetValue(), Avatar->GetActorRotation());
		if (Step.ImpactHitStopDuration > 0.f)
		{
			if (UHitStopSubsys* HitStop = Avatar->GetWorld()->GetSubsystem<UHitStopSubsys>())
			{
				HitStop->RequestHitStop(Step.ImpactHitStopDuration, Step.ImpactHitStopTimeDilation);
			}
		}
		if (Step.ImpactCameraZoomRatio > 0.f)
		{
			if (APlayerChar* PlayerChar = Cast<APlayerChar>(Avatar))
			{
				PlayerChar->PlayImpactZoom(Step.ImpactCameraZoomRatio, Step.ImpactCameraZoomInTime, Step.ImpactCameraZoomOutTime);
			}
		}
	}
}

void UComboAttackGA::PlaySwingFeedback(const FWeaponComboStep& Step) const
{
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Avatar || Step.SwingFeedback.IsEmpty())
	{
		return;
	}

	// 판정 범위 = 앞쪽 HitForwardOffset에서 HitRange만큼 쓸고 지나가는 반지름 HitRadius 구 (ShowAttackRange와 같은 범위)
	const FVector Forward = Avatar->GetActorForwardVector().GetSafeNormal2D();
	const float HalfLength = Step.HitRange * 0.5f + Step.HitRadius;
	const float HalfWidth = Step.HitRadius;
	const float HalfHeight = Avatar->GetCapsuleComponent() ? Avatar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	const FVector Center = Avatar->GetActorLocation() + Forward * (Step.HitForwardOffset + Step.HitRange * 0.5f)
		- FVector(0.f, 0.f, HalfHeight);

	FImpactFeedback Feedback = Step.SwingFeedback;
	if (Step.SwingEffectBaseRadius > UE_KINDA_SMALL_NUMBER)
	{
		const float Base = Step.SwingEffectBaseRadius;
		const FVector AreaScale = Step.bStretchSwingEffect
			? FVector(HalfLength / Base, HalfWidth / Base, HalfWidth / Base)
			: FVector(FMath::Max(HalfLength, HalfWidth) / Base);
		Feedback.EffectScale *= AreaScale;
	}
	UFeedbackSubsys::Play(Avatar, Feedback, Center, Forward.Rotation());
}

void UComboAttackGA::ShowAttackRange(const FWeaponComboStep& Step)
{
	HideAttackRange();
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UWorld* World = GetWorld();
	UEnemyTelegraphSubsys* Subsys = World ? World->GetSubsystem<UEnemyTelegraphSubsys>() : nullptr;
	if (!AttackRangeClass || !Avatar || !Subsys || Step.HitRange + Step.HitRadius * 2.f <= 0.f)
	{
		return;
	}

	const float HalfHeight = Avatar->GetCapsuleComponent() ? Avatar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	AttackRange = Subsys->ShowTelegraph(AttackRangeClass, Avatar, Avatar->GetActorLocation() - FVector(0.f, 0.f, HalfHeight),
		Avatar->GetActorForwardVector(), Step.HitForwardOffset - Step.HitRadius, Step.HitRange + Step.HitRadius * 2.f,
		Step.HitRadius * 2.f, 0.f);
	if (AttackRange)
	{
		AttackRange->AttachToActor(Avatar, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void UComboAttackGA::HideAttackRange()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AttackRangeTimer);
		if (AttackRange)
		{
			if (UEnemyTelegraphSubsys* Subsys = World->GetSubsystem<UEnemyTelegraphSubsys>())
			{
				Subsys->HideTelegraph(AttackRange);
			}
		}
	}
	AttackRange = nullptr;
}

void UComboAttackGA::ApplyStepPlayRate(const FWeaponComboStep& Step)
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	if (!Weapon || !AnimInstance)
	{
		return;
	}

	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const float FinisherSpeed = Step.bIsFinisher && ASC
		? ASC->GetNumericAttribute(UStatAttrSet::GetFinisherAttackSpeedAttribute())
		: 1.f;
	AnimInstance->Montage_SetPlayRate(Weapon->ComboMontage, FinisherSpeed > 0.f ? FinisherSpeed : 1.f);
}

void UComboAttackGA::PlayStepAnimation()
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	UWorld* World = GetWorld();
	if (!Weapon || !Weapon->Steps.IsValidIndex(CurrentStepIndex) || !AnimInstance || !World)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	const FWeaponComboStep& Step = Weapon->Steps[CurrentStepIndex];
	ClearStepTimers();
	bStepNextWindowOpen = false;
	bNextStepQueued = false;

	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	float FinisherSpeed = Step.bIsFinisher && ASC ? ASC->GetNumericAttribute(UStatAttrSet::GetFinisherAttackSpeedAttribute()) : 1.f;
	if (FinisherSpeed <= 0.f)
	{
		FinisherSpeed = 1.f;
	}
	const float Rate = FMath::Max(0.05f, Step.AnimPlayRate * FinisherSpeed);

	UAnimMontage* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Step.Animation, Weapon->StepAnimSlot,
		Step.AnimBlendInTime, Step.AnimBlendOutTime, 1.f);
	if (!Montage)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	// 이전 타 태스크를 먼저 끝내 그 몽타주가 끊기는 이벤트가 어빌리티를 끝내지 않게 한다.
	if (UAbilityTask_PlayMontageAndWait* PreviousTask = StepMontageTask.Get())
	{
		PreviousTask->EndTask();
	}
	StepMontage = Montage;

	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, TEXT("ComboStepAnim"), Montage, Rate, NAME_None, true, 1.f, Step.AnimStartTime);
	Task->OnCompleted.AddDynamic(this, &UComboAttackGA::OnStepMontageFinished);
	Task->OnBlendOut.AddDynamic(this, &UComboAttackGA::OnStepMontageFinished);
	Task->OnInterrupted.AddDynamic(this, &UComboAttackGA::OnStepMontageFinished);
	Task->OnCancelled.AddDynamic(this, &UComboAttackGA::OnStepMontageFinished);
	StepMontageTask = Task;
	Task->ReadyForActivation();
	if (!IsActive())
	{
		return;
	}

	FTimerManager& Timers = World->GetTimerManager();
	const float HitDelay = FMath::Max(0.f, Step.HitTime - Step.AnimStartTime) / Rate;
	const float NextDelay = FMath::Max(0.f, Step.NextTime - Step.AnimStartTime) / Rate;
	if (HitDelay > 0.f)
	{
		Timers.SetTimer(StepHitTimer, this, &UComboAttackGA::OnStepHitTimer, HitDelay, false);
	}
	else
	{
		OnStepHitTimer();
	}
	if (Weapon->Steps.IsValidIndex(CurrentStepIndex + 1))
	{
		Timers.SetTimer(StepNextTimer, this, &UComboAttackGA::OnStepNextTimer, FMath::Max(NextDelay, KINDA_SMALL_NUMBER), false);
	}

	StartComboStepDash(this, Cast<ACharacter>(GetAvatarActorFromActorInfo()), Step, StepDashTask);
	ShowAttackRange(Step);
}

bool UComboAttackGA::AdvanceToNextStep(float AimYaw)
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (!Weapon || !Weapon->Steps.IsValidIndex(CurrentStepIndex + 1))
	{
		return false;
	}

	++CurrentStepIndex;
	if (AActor* Avatar = GetAvatarActorFromActorInfo())
	{
		Avatar->SetActorRotation(FRotator(0.f, AimYaw, 0.f));
	}
	PlayStepAnimation();
	return true;
}

void UComboAttackGA::OnStepHitTimer()
{
	const UWeaponDefinitionDA* Weapon = GetWeapon();
	if (IsActive() && Weapon && Weapon->Steps.IsValidIndex(CurrentStepIndex))
	{
		PerformHit(Weapon->Steps[CurrentStepIndex]);
	}
}

void UComboAttackGA::OnStepNextTimer()
{
	if (!IsActive())
	{
		return;
	}
	if (bNextStepQueued)
	{
		bNextStepQueued = false;
		AdvanceToNextStep(QueuedAimYaw);
		return;
	}
	bStepNextWindowOpen = true;
}

void UComboAttackGA::OnStepMontageFinished()
{
	// 다음 타로 바꾸는 중에 끊긴 이전 몽타주의 이벤트는 무시한다.
	UAnimInstance* AnimInstance = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
	if (AnimInstance && StepMontage && AnimInstance->Montage_IsActive(StepMontage) && !AnimInstance->Montage_GetIsStopped(StepMontage))
	{
		return;
	}
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UComboAttackGA::ClearStepTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StepHitTimer);
		World->GetTimerManager().ClearTimer(StepNextTimer);
	}
}
