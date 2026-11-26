#include "GAS/Ability/EnemyChargeGA.h"

#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "TimerManager.h"

namespace
{
	constexpr float ChargeContactCheckInterval = 0.02f;
}

void UEnemyChargeGA::StartAttack()
{
	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		Character->ConsumeMovementInputVector();
		Character->GetCharacterMovement()->StopMovementImmediately();
	}

	if (bShowWindupTelegraph)
	{
		OnChargeWindup();
	}

	if (IsActive())
	{
		if (WindupTime > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyChargeGA::BeginCharge, WindupTime);
		}
		else
		{
			BeginCharge();
		}
	}
}

void UEnemyChargeGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}

	EndCharge();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyChargeGA::BeginCharge()
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	UWorld* World = GetWorld();
	if (!Movement || !World || ChargeDuration <= 0.f)
	{
		FinishAttack();
		return;
	}

	TSharedPtr<FRootMotionSource_ConstantForce> RootMotion = MakeShared<FRootMotionSource_ConstantForce>();
	RootMotion->AccumulateMode = ERootMotionAccumulateMode::Override;
	RootMotion->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	RootMotion->Force = GetAttackDirection() * (ChargeDistance / ChargeDuration);
	RootMotion->Duration = ChargeDuration;
	RootMotion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	RootMotion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	RootMotionSourceId = Movement->ApplyRootMotionSource(RootMotion);
	if (RootMotionSourceId == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		FinishAttack();
		return;
	}

	bCharging = true;
	ChargeEndTime = World->GetTimeSeconds() + ChargeDuration;
	OnChargeStarted();
	if (!bCharging)
	{
		return;
	}

	FTimerManagerTimerParameters ContactTimerParams;
	ContactTimerParams.bLoop = true;
	ContactTimerParams.bMaxOncePerFrame = true;
	World->GetTimerManager().SetTimer(ChargeTickTimer, this, &UEnemyChargeGA::TickCharge,
		ChargeContactCheckInterval, ContactTimerParams);
	TickCharge();
}

void UEnemyChargeGA::TickCharge()
{
	if (!bCharging)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UWorld* World = GetWorld();
	if (!IsValid(Character) || !World)
	{
		FinishAttack();
		return;
	}

	const FVector Location = Character->GetActorLocation();
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyCharge), false, Character);
	const FCollisionObjectQueryParams ObjectParams(ECC_TO_BITFIELD(ECC_Pawn) | ECC_TO_BITFIELD(ECC_WorldDynamic));
	const float Radius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius() + ContactRadiusBonus;

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Location, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(Radius), QueryParams);

	bool bStopOnHit = false;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const bool bHit = ApplyHitToTarget(Overlap.GetActor());
		if (!bCharging)
		{
			return;
		}
		if (bHit && bStopOnFirstHit)
		{
			bStopOnHit = true;
			break;
		}
	}

	FHitResult WallHit;
	if (bStopOnHit || World->GetTimeSeconds() >= ChargeEndTime
		|| (WallCheckDistance > 0.f && World->LineTraceSingleByObjectType(WallHit, Location,
			Location + GetAttackDirection() * WallCheckDistance, FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams)))
	{
		EndCharge();
		if (RecoveryTime > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyChargeGA::FinishAttack, RecoveryTime);
		}
		else
		{
			FinishAttack();
		}
	}
}

void UEnemyChargeGA::EndCharge()
{
	if (!bCharging)
	{
		return;
	}

	bCharging = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChargeTickTimer);
	}
	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->RemoveRootMotionSourceByID(RootMotionSourceId);
		}
	}
	RootMotionSourceId = static_cast<uint16>(ERootMotionSourceID::Invalid);
}
