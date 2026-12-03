#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/FeedbackData.h"
#include "DodgeGA.generated.h"

class UAnimMontage;

/**
 * 회피. 입력 방향(없으면 정면)으로 일정 거리를 짧게 이동하고, 이동하는 동안 State.Dodging(무적)을 가진다.
 * 캐릭터 방향은 직접 바꾸지 않는다(3인칭: 플레이어는 이동 컴포넌트가 이동 방향으로 돌린다).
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

	/** 재사용 대기 시간 (초). 쿨다운 GE에 SetByCaller.Duration으로 전달한다. 소유자 UStatAttrSet::DodgeCooldownRate(가죽 회피 쿨감)를 곱한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0"))
	float CooldownDuration = 0.f;

	/** 회피를 시작할 때 피드백 (M3-2, 본문 T036). 위치·회전 = 아바타. 보통 소리·먼지만 */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Feedback")
	FImpactFeedback DodgeFeedback;

	/** 회피 중 재생할 몽타주 (선택) */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	TObjectPtr<UAnimMontage> DodgeMontage;

	/**
	 * 회피하는 동안 캡슐이 무시할 채널 (2026-12-03 사용자 요청: 적 사이로 빠져나가게). 기본 Pawn — 적은 통과하고 벽·바닥은 그대로 막힌다.
	 * 끝나면 원래 응답으로 되돌린다
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Collision")
	TArray<TEnumAsByte<ECollisionChannel>> IgnoredChannelsWhileDodging;

	/**
	 * 회피가 끝났을 때 아직 IgnoredChannelsWhileDodging 오브젝트와 겹쳐 있으면 겹침이 풀릴 때까지 무시를 이 시간(초)까지 더 유지한다.
	 * 그래도 겹쳐 있으면 되돌리고 이동 컴포넌트의 밀어내기에 맡긴다
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Collision", meta = (ClampMin = "0"))
	float MaxExtraIgnoreTime = 0.5f;

	/** 위 겹침 확인 간격(초) */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Collision", meta = (ClampMin = "0.01"))
	float OverlapCheckInterval = 0.05f;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnDodgeFinished();

	/** 캡슐 응답을 바꾼다(이미 바꿔 둔 상태면 원래 값은 그대로 둔다) */
	void BeginIgnoreCollision(ACharacter* Character);

	/** 겹침이 없거나 시간이 다 되면 되돌린다. 아니면 OverlapCheckInterval 뒤 다시 확인 */
	void TryRestoreCollision();

	bool IsOverlappingIgnoredObjects(const ACharacter* Character) const;

	TWeakObjectPtr<ACharacter> IgnoringCharacter;
	TMap<TEnumAsByte<ECollisionChannel>, TEnumAsByte<ECollisionResponse>> SavedResponses;
	FTimerHandle RestoreTimer;
	double RestoreDeadline = 0.0;
};
