#include "GAS/Ability/EnemyChargeGA.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

void UEnemyChargeGA::StartAttack()
{
	// T016: 헤더 동작 계약 1~3
	FinishAttack();
}

void UEnemyChargeGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// T016: 돌진 중이면 루트 모션 제거·타이머 정리
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEnemyChargeGA::BeginCharge()
{
	// T016
}

void UEnemyChargeGA::TickCharge()
{
	// T016
}

void UEnemyChargeGA::EndCharge()
{
	// T016
}
