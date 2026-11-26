#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "EnemyReactGA.generated.h"

class UGameplayEffect;

/**
 * 적 반응 어빌리티 (M2-4, 본문 T016). 블루프린트 기본값의 AbilityTriggers(GameplayEvent)로 발동해 자신에게 GE를 걸고 끝난다.
 * 예: 광석 딱정벌레 — 트리거 Event.Hit.Finisher(UComboAttackGA가 피니시에 맞은 대상에 보낸다)
 *     → SelfEffect = 껍질 GE 제거 GE(RemoveOtherGameplayEffect). 껍질 = StartupEffects의 Infinite GE(DamageReduction, State 태그 등).
 * 공격이 아니라 Ability.EnemyAttack을 갖지 않고, 경직·기절 중에도 발동한다(ActivationBlockedTags = State.Dead만).
 *
 * 동작 계약 (InstancedPerActor)
 * - ActivateAbility: MaxActivations > 0이고 횟수를 다 썼으면 바로 EndAbility.
 *   SelfEffect가 있으면 레벨 = 어빌리티 레벨, SetByCaller = SelfEffectSetByCallers로 자신에게 적용.
 *   ActivationCount++ → OnReacted(BP 연출, 트리거 Payload.Instigator) → EndAbility.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemyReactGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UEnemyReactGA();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy React")
	void OnReacted(AActor* ReactInstigator);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy React")
	TSubclassOf<UGameplayEffect> SelfEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy React")
	TMap<FGameplayTag, float> SelfEffectSetByCallers;

	/** 최대 발동 횟수 (0 = 제한 없음. 껍질은 한 번만 깨지므로 1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy React", meta = (ClampMin = "0"))
	int32 MaxActivations = 0;

private:
	int32 ActivationCount = 0;
};
