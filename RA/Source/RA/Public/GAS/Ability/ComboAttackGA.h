#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ComboAttackGA.generated.h"

class UWeaponDefinitionDA;
struct FWeaponComboStep;

/**
 * 무기 3연타 콤보. 무기별 차이는 UWeaponDefinitionDA로만 둔다.
 *
 * 흐름
 * 1. 활성화되면 장착 무기의 콤보 몽타주를 첫 타 섹션부터 재생한다.
 * 2. 재생 중 공격 입력(Event.Input.Attack)이 오면 다음 타를 예약한다.
 * 3. 몽타주의 UComboHitAN(Event.Combo.Hit) 시점에 현재 타의 범위로 판정하고 피해 GE를 적용한다.
 *    적중한 대상마다 룬 훅 이벤트(BasicHit 또는 ComboFinisherHit)를 자신에게 보낸다.
 * 4. UComboNextAN(Event.Combo.Next) 시점에 예약이 있으면 다음 타 섹션으로 넘어간다.
 * 5. 몽타주가 끝나거나 끊기면 어빌리티를 끝낸다.
 */
UCLASS()
class RA_API UComboAttackGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UComboAttackGA();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	/** 판정 범위를 디버그 선으로 그린다 */
	UPROPERTY(EditDefaultsOnly, Category = "Debug")
	bool bDrawDebugHit = false;

	/** 디버그 선 표시 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "Debug", meta = (EditCondition = "bDrawDebugHit", ClampMin = "0"))
	float DebugDrawDuration = 1.f;

private:
	UFUNCTION()
	void OnMontageFinished();

	UFUNCTION()
	void OnAttackInput(FGameplayEventData Payload);

	UFUNCTION()
	void OnComboHit(FGameplayEventData Payload);

	UFUNCTION()
	void OnComboNext(FGameplayEventData Payload);

	const UWeaponDefinitionDA* GetWeapon() const;
	void PerformHit(const FWeaponComboStep& Step);

	int32 CurrentStepIndex = 0;
	bool bNextStepQueued = false;
};
