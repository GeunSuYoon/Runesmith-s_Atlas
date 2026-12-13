#include "Component/HitReactComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "RA.h"
#include "Subsystem/FeedbackSubsys.h"
#include "Subsystem/HitStopSubsys.h"
#include "TimerManager.h"

namespace
{
	const FName HitReactPushName(TEXT("HitReactPush"));
}

UHitReactComp::UHitReactComp()
{
	PrimaryComponentTick.bCanEverTick = false;

	SkipPushTags.AddTag(RATags::Status_Knockback);
	SuperArmorTags.AddTag(RATags::State_StaggerResist);
	IgnoreDamageEffectTags.AddTag(RATags::Effect_Hit_NoReact);
}

bool UHitReactComp::IsInvincible() const
{
	const UAbilitySystemComponent* ASC = GetOwnerASC();
	return ASC && ASC->HasMatchingGameplayTag(RATags::State_Invincible);
}

void UHitReactComp::BeginPlay()
{
	Super::BeginPlay();

	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		DamagedHandle = ASC->GenericGameplayEventCallbacks.FindOrAdd(RATags::Event_Stat_Damaged)
			.AddUObject(this, &UHitReactComp::OnDamaged);
	}
}

void UHitReactComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		if (auto* Callbacks = ASC->GenericGameplayEventCallbacks.Find(RATags::Event_Stat_Damaged))
		{
			Callbacks->Remove(DamagedHandle);
		}
	}
	DamagedHandle.Reset();

	ResetReactState();
	Super::EndPlay(EndPlayReason);
}

void UHitReactComp::ResetReactState()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StaggerTimer);
		World->GetTimerManager().ClearTimer(AttackBlockTimer);
	}
	EndStagger();
	EndAttackBlock();
	EndInvincible();
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->RemoveRootMotionSource(HitReactPushName);
		}
	}
}

void UHitReactComp::OnDamaged(const FGameplayEventData* Payload)
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (!Payload || Payload->EventMagnitude <= 0.f || !ASC || ASC->HasMatchingGameplayTag(RATags::State_Dead)
		|| Payload->InstigatorTags.HasAny(IgnoreDamageEffectTags))
	{
		return;
	}

	if (!HitMontage && StaggerDuration <= 0.f && AttackBlockDuration <= 0.f && PushDistance <= 0.f
		&& HitStopDuration <= 0.f && InvincibleDuration <= 0.f)
	{
		return;
	}

	AActor* Attacker = const_cast<AActor*>(ToRawPtr(Payload->Instigator));
	const float Damage = Payload->EventMagnitude;
	const bool bSuperArmor = ASC->HasAnyMatchingGameplayTags(SuperArmorTags);
	if (!bSuperArmor)
	{
		if (HitMontage)
		{
			const ACharacter* Character = Cast<ACharacter>(GetOwner());
			USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
			if (UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr)
			{
				if (UAnimMontage* Montage = Cast<UAnimMontage>(HitMontage))
				{
					AnimInstance->Montage_Play(Montage, HitMontagePlayRate);
				}
				else
				{
					AnimInstance->PlaySlotAnimationAsDynamicMontage(HitMontage, HitAnimSlot, 0.05f, 0.15f, HitMontagePlayRate);
				}
			}
		}
		StartStagger();
		StartAttackBlock();
		if (!ASC->HasAnyMatchingGameplayTags(SkipPushTags))
		{
			StartPush(Attacker);
		}
	}

	if (HitStopDuration > 0.f)
	{
		if (UHitStopSubsys* HitStop = GetWorld()->GetSubsystem<UHitStopSubsys>())
		{
			HitStop->RequestHitStop(HitStopDuration, HitStopTimeDilation);
		}
	}
	StartInvincible();
	if (const AActor* Owner = GetOwner())
	{
		UFeedbackSubsys::Play(this, ReactFeedback, Owner->GetActorLocation(), Owner->GetActorRotation());
	}
	OnHitReacted.Broadcast(Attacker, Damage, bSuperArmor);
	ReceiveHitReacted(Attacker, Damage, bSuperArmor);
}

void UHitReactComp::StartStagger()
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (StaggerDuration <= 0.f || !ASC)
	{
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(StaggerTimer, this, &UHitReactComp::EndStagger, StaggerDuration);
	if (!bStaggerTagAdded)
	{
		bStaggerTagAdded = true;
		ASC->SetLooseGameplayTagCount(RATags::State_Staggered, 1);
	}
	if (!CancelAbilityTags.IsEmpty())
	{
		ASC->CancelAbilities(&CancelAbilityTags);
	}
}

void UHitReactComp::EndStagger()
{
	if (bStaggerTagAdded)
	{
		bStaggerTagAdded = false;
		if (UAbilitySystemComponent* ASC = GetOwnerASC())
		{
			ASC->SetLooseGameplayTagCount(RATags::State_Staggered, 0);
		}
	}
}

void UHitReactComp::StartAttackBlock()
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (AttackBlockDuration <= 0.f || !ASC)
	{
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(AttackBlockTimer, this, &UHitReactComp::EndAttackBlock, AttackBlockDuration);
	UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s hit recovery %.2fs"), *GetNameSafe(GetOwner()), AttackBlockDuration);
	if (!bAttackBlockTagAdded)
	{
		bAttackBlockTagAdded = true;
		ASC->SetLooseGameplayTagCount(RATags::State_HitRecovery, 1);
	}
}

void UHitReactComp::EndAttackBlock()
{
	if (bAttackBlockTagAdded)
	{
		bAttackBlockTagAdded = false;
		if (UAbilitySystemComponent* ASC = GetOwnerASC())
		{
			ASC->SetLooseGameplayTagCount(RATags::State_HitRecovery, 0);
		}
	}
}

void UHitReactComp::StartPush(const AActor* Attacker)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	// 공격 쪽이 피해 GE에 SetByCaller.PushScale을 넣으면(무기 타별 배율) 기본 거리에 곱한다.
	const UAbilitySystemComponent* ASC = GetOwnerASC();
	const UStatAttrSet* Stats = ASC ? ASC->GetSet<UStatAttrSet>() : nullptr;
	const float Distance = PushDistance * (Stats ? Stats->GetDamagePushScale() : 1.f);
	if (!Movement || Distance <= 0.f || PushDuration <= 0.f)
	{
		return;
	}

	FVector Direction = IsValid(Attacker)
		? (Character->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D()
		: FVector::ZeroVector;
	if (Direction.IsNearlyZero())
	{
		Direction = -Character->GetActorForwardVector().GetSafeNormal2D();
	}

	TSharedRef<FRootMotionSource_ConstantForce> Push = MakeShared<FRootMotionSource_ConstantForce>();
	Push->InstanceName = HitReactPushName;
	Push->Force = Direction * (Distance / PushDuration);
	Push->Duration = PushDuration;
	Push->AccumulateMode = ERootMotionAccumulateMode::Override;
	Push->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Push->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	Push->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Movement->RemoveRootMotionSource(HitReactPushName);
	Movement->ApplyRootMotionSource(Push);
}

void UHitReactComp::StartInvincible()
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (InvincibleDuration <= 0.f || !ASC)
	{
		return;
	}

	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(InvincibleTimer, this, &UHitReactComp::EndInvincible, InvincibleDuration);
	if (BlinkInterval > 0.f)
	{
		Timers.SetTimer(BlinkTimer, this, &UHitReactComp::ToggleBlink, BlinkInterval, true);
	}
	if (!bInvincibleTagAdded)
	{
		bInvincibleTagAdded = true;
		ASC->SetLooseGameplayTagCount(RATags::State_Invincible, 1);
	}
}

void UHitReactComp::EndInvincible()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InvincibleTimer);
		World->GetTimerManager().ClearTimer(BlinkTimer);
	}
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			Mesh->SetVisibility(true, true);
		}
	}
	if (bInvincibleTagAdded)
	{
		bInvincibleTagAdded = false;
		if (UAbilitySystemComponent* ASC = GetOwnerASC())
		{
			ASC->SetLooseGameplayTagCount(RATags::State_Invincible, 0);
		}
	}
}

void UHitReactComp::ToggleBlink()
{
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			Mesh->SetVisibility(!Mesh->GetVisibleFlag(), true);
		}
	}
}

UAbilitySystemComponent* UHitReactComp::GetOwnerASC() const
{
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
}
