#include "GAS/Ability/DodgeGA.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "Subsystem/FeedbackSubsys.h"

UDodgeGA::UDodgeGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(RATags::Ability_Dodge);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(RATags::State_Dodging);
	CancelAbilitiesWithTag.AddTag(RATags::Ability_Combo);
	ActivationBlockedTags.AddTag(RATags::State_Dead);
	ActivationBlockedTags.AddTag(RATags::Status_Stun);

	IgnoredChannelsWhileDodging.Add(ECC_Pawn);
}

void UDodgeGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	const float Strength = DodgeDistance / DodgeDuration;
	const float ClampSpeed = Character->GetCharacterMovement()->GetMaxSpeed();

	UAbilityTask_ApplyRootMotionConstantForce* MoveTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this, NAME_None, Direction, Strength, DodgeDuration, false, nullptr,
		ERootMotionFinishVelocityMode::ClampVelocity, FVector::ZeroVector, ClampSpeed, false);
	MoveTask->OnFinish.AddDynamic(this, &UDodgeGA::OnDodgeFinished);

	if (DodgeMontage)
	{
		UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, DodgeMontage);
		MontageTask->ReadyForActivation();
	}

	BeginIgnoreCollision(Character);
	MoveTask->ReadyForActivation();
	UFeedbackSubsys::Play(Character, DodgeFeedback, Character->GetActorLocation(), Character->GetActorRotation());
}

void UDodgeGA::OnDodgeFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UDodgeGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (const ACharacter* Character = IgnoringCharacter.Get())
	{
		RestoreDeadline = Character->GetWorld()->GetTimeSeconds() + MaxExtraIgnoreTime;
		TryRestoreCollision();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDodgeGA::BeginIgnoreCollision(ACharacter* Character)
{
	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	if (!Capsule || IgnoredChannelsWhileDodging.IsEmpty())
	{
		return;
	}
	Character->GetWorldTimerManager().ClearTimer(RestoreTimer);
	if (IgnoringCharacter.Get() != Character)
	{
		SavedResponses.Reset();
		for (const TEnumAsByte<ECollisionChannel> Channel : IgnoredChannelsWhileDodging)
		{
			SavedResponses.Add(Channel, Capsule->GetCollisionResponseToChannel(Channel));
		}
		IgnoringCharacter = Character;
	}
	for (const TEnumAsByte<ECollisionChannel> Channel : IgnoredChannelsWhileDodging)
	{
		Capsule->SetCollisionResponseToChannel(Channel, ECR_Ignore);
	}
}

void UDodgeGA::TryRestoreCollision()
{
	ACharacter* Character = IgnoringCharacter.Get();
	if (!Character)
	{
		SavedResponses.Reset();
		return;
	}
	UWorld* World = Character->GetWorld();
	if (World && World->GetTimeSeconds() < RestoreDeadline && IsOverlappingIgnoredObjects(Character))
	{
		World->GetTimerManager().SetTimer(RestoreTimer, FTimerDelegate::CreateUObject(this, &UDodgeGA::TryRestoreCollision),
			OverlapCheckInterval, false);
		return;
	}

	if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
	{
		for (const TPair<TEnumAsByte<ECollisionChannel>, TEnumAsByte<ECollisionResponse>>& Pair : SavedResponses)
		{
			Capsule->SetCollisionResponseToChannel(Pair.Key, Pair.Value);
		}
	}
	SavedResponses.Reset();
	IgnoringCharacter.Reset();
}

bool UDodgeGA::IsOverlappingIgnoredObjects(const ACharacter* Character) const
{
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	if (!Capsule)
	{
		return false;
	}
	FCollisionObjectQueryParams ObjectParams;
	for (const TEnumAsByte<ECollisionChannel> Channel : IgnoredChannelsWhileDodging)
	{
		ObjectParams.AddObjectTypesToQuery(Channel);
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DodgeOverlap), false, Character);
	return Character->GetWorld()->OverlapAnyTestByObjectType(Capsule->GetComponentLocation(), Capsule->GetComponentQuat(), ObjectParams,
		Capsule->GetCollisionShape(), Params);
}

void UDodgeGA::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	UGameplayEffect* CooldownGE = GetCooldownGameplayEffect();
	if (!CooldownGE || CooldownDuration <= 0.f)
	{
		return;
	}

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(CooldownGE->GetClass(), GetAbilityLevel());
	if (Spec.IsValid())
	{
		// 가죽 방어구 회피 쿨감 (UStatAttrSet::DodgeCooldownRate, 기본 1)
		float Rate = 1.f;
		if (const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr)
		{
			bool bFound = false;
			const float Value = ASC->GetGameplayAttributeValue(UStatAttrSet::GetDodgeCooldownRateAttribute(), bFound);
			if (bFound)
			{
				Rate = FMath::Max(Value, 0.05f);
			}
		}
		Spec.Data->SetSetByCallerMagnitude(RATags::SetByCaller_Duration, CooldownDuration * Rate);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
	}
}
