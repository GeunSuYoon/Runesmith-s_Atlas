#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/RuneDefinitionDA.h"
#include "RuneFollowUpGA.generated.h"

class ARuneEffectAct;
class UAbilitySystemComponent;

/**
 * 룬 후속 효과 어빌리티 (M2-1). 룬 주인 쪽에서 "효과 자신의 이벤트"에 반응한다.
 * 예: 수호 2중첩 방어막 파괴 → 주변 피해, 수호 3중첩 방어막 재생성(피격 후 8초 대기, 방당 1회), 흡혈 3중첩 초과 회복 → 혈기.
 *
 * 부여: URuneCombatComp가 FRuneStackLevel::GrantedAbilities로 준다. 레벨 = 중첩, SourceObject = 룬 정의.
 * 발동: 블루프린트 기본값의 AbilityTriggers(엔진 기능, 예: GameplayEvent Event.Stat.ShieldBroken)로 발동한다.
 *       이 어빌리티는 룬 최초 발동 훅(Event.Rune.*)을 다시 보내지 않는다.
 *
 * 동작 계약 (InstancedPerActor)
 * 1. ActivateAbility: 남은 발동 횟수가 없으면(MaxActivations > 0이고 ActivationCount ≥ MaxActivations) 바로 EndAbility.
 * 2. Delay(레벨 = 중첩) > 0이면 기다린다. 기다리는 동안 DelayResetEventTags 이벤트가 주인에게 오면 대기를 처음부터 다시 센다
 *    (예: Event.Stat.Damaged = "피격 후 8초"). 기다리는 중 다시 트리거되면 무시한다.
 * 3. 실행: ActivationCount++ 후
 *    - SelfEffect가 있으면 주인에게 적용 (레벨 = 중첩, SetByCaller = SetByCallerValues, bScaleByEventMagnitude면 트리거 EventMagnitude를 곱한다)
 *    - SpawnEffectActor가 있으면 주인 위치·방향에 ARuneEffectAct::SpawnRuneEffect로 놓는다
 *      (Context: Rune = SourceObject, Stack = 어빌리티 레벨, TargetActor = 트리거 Payload.Instigator, EventMagnitude = 트리거 EventMagnitude,
 *       SetByCallerMagnitudes = SetByCallerValues를 레벨로 읽고 배율을 곱한 값)
 *    - OnFollowUpExecuted(BP 연출) 후 EndAbility.
 * 4. 횟수 초기화: OnGiveAbility에서 주인 ASC의 ActivationResetEventTags 이벤트를 듣고, 오면 ActivationCount = 0
 *    (예: Event.Rune.RoomEnter = "방당 1회"). OnRemoveAbility에서 구독을 해제한다. 룬 훅을 듣기만 하고 보내지 않는다.
 */
UCLASS(Abstract, Blueprintable)
class RA_API URuneFollowUpGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	URuneFollowUpGA();

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	/** 실행이 끝났을 때 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnFollowUpExecuted();

	/** 주인에게 적용할 GE (방어막 재생성, 혈기 등). 비우면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	TSubclassOf<UGameplayEffect> SelfEffect;

	/** 주인 위치에 놓을 효과 액터 (방어막 파괴 피해 등). 비우면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	TSubclassOf<ARuneEffectAct> SpawnEffectActor;

	/** SelfEffect와 효과 액터에 넘길 SetByCaller 수치 (레벨 = 중첩) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	TArray<FRuneSetByCaller> SetByCallerValues;

	/** true면 SetByCaller 수치에 트리거 이벤트의 EventMagnitude를 곱한다 (0 이하면 곱하지 않는다). 예: 방어막 최고치 × 1.0 = 피해 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	bool bScaleByEventMagnitude = false;

	/** 트리거 후 실행까지 기다리는 시간 (초). 0이면 바로. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	FScalableFloat Delay;

	/** 기다리는 동안 이 이벤트가 주인에게 오면 대기를 처음부터 다시 센다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	FGameplayTagContainer DelayResetEventTags;

	/** 초기화 사이에 실행할 수 있는 횟수. 0이면 제한 없음. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	FScalableFloat MaxActivations;

	/** 이 이벤트가 주인에게 오면 실행 횟수를 0으로 되돌린다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune FollowUp")
	FGameplayTagContainer ActivationResetEventTags;

private:
	/** 대기가 끝났을 때 실행한다 (계약 3) */
	void ExecuteFollowUp();

	/** 대기 중 리셋 이벤트 */
	void OnDelayResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload);

	/** 횟수 초기화 이벤트 */
	void OnActivationResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload);

	/** 초기화 사이에 실행한 횟수 */
	int32 ActivationCount = 0;

	/** 이번 발동의 트리거 이벤트 */
	FGameplayEventData TriggerPayload;

	FTimerHandle DelayTimerHandle;
	FDelegateHandle DelayResetHandle;
	FDelegateHandle ActivationResetHandle;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
};
