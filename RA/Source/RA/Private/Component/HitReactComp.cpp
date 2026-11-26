#include "Component/HitReactComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GAS/RAGameplayTags.h"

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

	// T014: 주인 ASC의 GenericGameplayEventCallbacks[Event.Stat.Damaged]에 OnDamaged를 등록한다 (DamagedHandle).
}

void UHitReactComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// T014: 이벤트 구독 해제, 타이머 정리, 메시 가시성 복구
	Super::EndPlay(EndPlayReason);
}

void UHitReactComp::OnDamaged(const FGameplayEventData* Payload)
{
	// T014: 헤더의 동작 계약 1~8
}

void UHitReactComp::StartStagger()
{
	// T014
}

void UHitReactComp::EndStagger()
{
	// T014
}

void UHitReactComp::StartPush(const AActor* Attacker)
{
	// T014
}

void UHitReactComp::StartInvincible()
{
	// T014
}

void UHitReactComp::EndInvincible()
{
	// T014
}

void UHitReactComp::ToggleBlink()
{
	// T014
}

UAbilitySystemComponent* UHitReactComp::GetOwnerASC() const
{
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
}
