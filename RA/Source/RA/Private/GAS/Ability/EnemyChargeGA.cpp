#include "GAS/Ability/EnemyChargeGA.h"

#include "Components/CapsuleComponent.h"
#include "Data/EnemyDataRow.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "RA.h"
#include "TimerManager.h"

namespace
{
	constexpr float ChargeContactCheckInterval = 0.02f;
}

void UEnemyChargeGA::ApplyEnemyData(const FEnemyDataRow& Data)
{
	Super::ApplyEnemyData(Data);
	ChargeDistance = Data.ChargeDistance;
	ChargeDuration = Data.ChargeDuration;
	ChargeOvershoot = Data.ChargeOvershoot;
}

bool UEnemyChargeGA::GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const
{
	// 조준을 고정하는 순간(뒷걸음을 마치고 멈춘 자리) 목표 너머 ChargeOvershoot까지 달리는 거리. 돌진은 이 길이 그대로 간다.
	const ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	const AActor* Target = GetAttackTarget();
	OutStart = 0.f;
	OutLength = ChargeDistance;
	if (bLimitChargeToTarget && Character && IsValid(Target))
	{
		const float Distance = FVector::Dist2D(Character->GetActorLocation(), Target->GetActorLocation());
		OutLength = FMath::Min(ChargeDistance, Distance + ChargeOvershoot);
	}
	const float Radius = Character && Character->GetCapsuleComponent() ? Character->GetCapsuleComponent()->GetScaledCapsuleRadius() : 40.f;
	OutWidth = (Radius + ContactRadiusBonus) * 2.f;
	return true;
}

void UEnemyChargeGA::StartAttack()
{
	// 이동 입력만 비운다. 속도는 건드리지 않는다(준비 중 뒷걸음 루트 모션은 기반 클래스가 이미 걸었다).
	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		Character->ConsumeMovementInputVector();
	}

	if (bShowWindupTelegraph)
	{
		OnChargeWindup();
	}

	if (IsActive())
	{
		if (GetTimeBeforeAttack() > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyChargeGA::BeginCharge, GetTimeBeforeAttack());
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

	if (bCharging)
	{
		const AActor* Avatar = GetAvatarActorFromActorInfo();
		UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s charge interrupted: moved %.0f / planned %.0f"), *GetNameSafe(Avatar),
			Avatar ? FVector::Dist2D(ChargeStartLocation, Avatar->GetActorLocation()) : 0.f, PlannedChargeLength);
	}
	EndCharge();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyChargeGA::BeginCharge()
{
	EndWindup();
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	UWorld* World = GetWorld();
	if (!Movement || !World || ChargeDuration <= 0.f)
	{
		FinishAttack();
		return;
	}

	// 속도는 ChargeDistance / ChargeDuration으로 고정하고, 거리는 경로 표시에 보인 길이(조준 고정 때 정한 값) 그대로 간다.
	const float Speed = ChargeDistance / ChargeDuration;
	float Length = ChargeDistance;
	const AActor* Target = GetAttackTarget();
	const float TargetDistance = IsValid(Target)
		? FVector::Dist2D(Character->GetActorLocation(), Target->GetActorLocation()) : -1.f;
	if (GetLockedAttackLength() > 0.f)
	{
		Length = GetLockedAttackLength();
	}
	else if (bLimitChargeToTarget && TargetDistance >= 0.f)
	{
		Length = FMath::Min(ChargeDistance, TargetDistance + ChargeOvershoot);
	}
	const float Duration = FMath::Max(Length / Speed, 0.05f);
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s charge: target %.0f, length %.0f (max %.0f)%s"), *Character->GetName(),
		TargetDistance, Length, ChargeDistance, TargetDistance > ChargeDistance ? TEXT(" OUT OF REACH") : TEXT(""));

	TSharedPtr<FRootMotionSource_ConstantForce> RootMotion = MakeShared<FRootMotionSource_ConstantForce>();
	RootMotion->AccumulateMode = ERootMotionAccumulateMode::Override;
	RootMotion->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	RootMotion->Force = GetAttackDirection() * Speed;
	RootMotion->Duration = Duration;
	RootMotion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	RootMotion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	RootMotionSourceId = Movement->ApplyRootMotionSource(RootMotion);
	if (RootMotionSourceId == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		FinishAttack();
		return;
	}

	bCharging = true;
	ChargeEndTime = World->GetTimeSeconds() + Duration;
	ChargeStartLocation = Character->GetActorLocation();
	PlannedChargeLength = Length;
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
	const bool bTimeUp = World->GetTimeSeconds() >= ChargeEndTime;
	const bool bWall = !bStopOnHit && !bTimeUp && WallCheckDistance > 0.f && World->LineTraceSingleByObjectType(WallHit, Location,
		Location + GetAttackDirection() * WallCheckDistance, FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams);
	if (bStopOnHit || bTimeUp || bWall)
	{
		UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s charge end: moved %.0f / planned %.0f, reason %s%s"), *Character->GetName(),
			FVector::Dist2D(ChargeStartLocation, Location), PlannedChargeLength,
			bStopOnHit ? TEXT("hit") : bWall ? TEXT("wall ") : TEXT("time"),
			bWall ? *GetNameSafe(WallHit.GetActor()) : TEXT(""));
		EndCharge();
		if (GetTimeAfterAttack() > 0.f)
		{
			World->GetTimerManager().SetTimer(PhaseTimer, this, &UEnemyChargeGA::FinishAttack, GetTimeAfterAttack());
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
	HideTelegraph();
}
