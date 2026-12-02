#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/FeedbackData.h"
#include "DodgeGA.generated.h"

class UAnimMontage;

/**
 * 회피. 입력 방향(없으면 정면)으로 일정 거리를 짧게 이동하고, 이동하는 동안 State.Dodging(무적)을 가진다.
 * 캐릭터 방향은 바꾸지 않는다(플레이어는 ARAPC가 계속 마우스 쪽으로 돌린다).
 * 진행 중인 콤보(Ability.Combo)는 취소한다.
 * 쿨다운 GE(CooldownGameplayEffectClass)는 지속 시간을 SetByCaller.Duration으로 받는다.
 */
UCLASS()
class RA_API UDodgeGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UDodgeGA();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

protected:
	/** 회피 이동 거리 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0"))
	float DodgeDistance = 0.f;

	/** 회피 이동 시간 = 무적 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01"))
	float DodgeDuration = 0.1f;

	/** 재사용 대기 시간 (초). 쿨다운 GE에 SetByCaller.Duration으로 전달한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0"))
	float CooldownDuration = 0.f;

	/** 회피를 시작할 때 피드백 (M3-2, 본문 T036). 위치·회전 = 아바타. 보통 소리·먼지만 */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Feedback")
	FImpactFeedback DodgeFeedback;

	/** 회피 중 재생할 몽타주 (선택) */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	TObjectPtr<UAnimMontage> DodgeMontage;

private:
	UFUNCTION()
	void OnDodgeFinished();
};
