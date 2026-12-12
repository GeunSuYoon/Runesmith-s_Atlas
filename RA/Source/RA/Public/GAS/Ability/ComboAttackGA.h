#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimEnums.h"
#include "ComboAttackGA.generated.h"

class AEnemyTelegraphAct;
class UAnimMontage;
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
 *    훅 Payload: Instigator = 자신, Target = 맞은 액터, EventMagnitude = 그 타의 피해 배율(룬 추가 피해 계산용)
 *    진영 (M2-4, 본문 T014): bIgnoreSameTeam이면 같은 진영·죽은 대상은 피해·룬 훅에서 뺀다.
 *    피니시 (M2-4, 본문 T014): bIsFinisher 타는 피해 스펙에 동적 에셋 태그 Effect.Hit.Finisher를 붙이고,
 *    맞은 액터에 GameplayEvent Event.Hit.Finisher(Instigator = 자신, Target = 맞은 액터)를 보낸다(룬 훅이 아닌 피격 쪽 이벤트,
 *    예: 광석 딱정벌레 껍질 깨짐). 적은 이 GA 대신 UEnemyAttackGA 계열을 쓴다(입력 예약·애님 노티파이 없이 시간으로 판정).
 * 방향 고정 (모든 공격 공통): 활성화되는 순간 소유자에게 State.AimLocked를 붙여 클릭한 방향으로 고정한다.
 *    다음 타 예약 입력의 EventMagnitude(클릭 순간의 조준 Yaw)를 기억했다가 다음 타가 시작될 때 그 방향으로 돌린다.
 *    어빌리티가 끝나면(완료·취소) 뗀다.
 * 4. UComboNextAN(Event.Combo.Next) 시점에 예약이 있으면 다음 타 섹션으로 넘어간다.
 * 5. 몽타주가 끝나거나 끊기면 어빌리티를 끝낸다.
 * 피니시 속도 (M2-1): 피니시 타(bIsFinisher) 섹션이 시작될 때 몽타주 재생 속도를 소유자의 UStatAttrSet::FinisherAttackSpeed로
 *    바꾸고(0 이하면 1), 피니시가 아닌 섹션이 시작되면 1로 되돌린다. 첫 타가 피니시인 무기도 같은 규칙이다.
 * 타별 애니메이션 (2026-12-12): 무기에 ComboMontage가 없으면(UWeaponDefinitionDA::UsesStepAnimations) 타마다 Step.Animation을
 *    무기 슬롯의 동적 몽타주로 재생하고, 3·4번의 노티파이 대신 Step.HitTime·NextTime 타이머로 판정·다음 타 전환을 한다.
 *    NextTime 뒤 애니메이션이 끝나기 전에 들어온 입력도 바로 다음 타로 잇는다. 피니시 속도는 재생 속도에 곱한다.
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

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	/**
	 * 판정에 걸리는 오브젝트 타입. 맞은 액터 중 ASC가 있는 것만 피해·룬 훅 대상이 된다.
	 * 기본값: Pawn(캐릭터), WorldDynamic(금 간 벽 등 부서지는 물체)
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hit")
	TArray<TEnumAsByte<ECollisionChannel>> HitObjectTypes;

	/**
	 * 같은 진영(Team.*) 대상을 판정에서 뺀다 (M2-4, 본문 T014). RACombat::IsValidAttackTarget(Source, Target, bIgnoreSameTeam)로 거른다.
	 * 진영 태그가 없는 대상(금 간 벽 등)은 그대로 맞는다. 죽은 대상(State.Dead)도 뺀다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hit")
	bool bIgnoreSameTeam = true;

	/**
	 * 공격 범위 표시 (M3-4, 사용자 요청). 각 타가 시작될 때 그 타의 판정 범위(구 스윕이 쓸고 지나가는 띠:
	 * HitForwardOffset − HitRadius부터 HitRange + 2 × HitRadius, 폭 2 × HitRadius)를 발밑에 깔고 캐릭터에 붙인다(대시해도 따라간다).
	 * 판정 뒤 AttackRangeLingerTime초에 지운다. 비우면 표시하지 않는다. 적 경로 표시와 같은 액터 클래스(AEnemyTelegraphAct)를 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Attack Range")
	TSubclassOf<AEnemyTelegraphAct> AttackRangeClass;

	UPROPERTY(EditDefaultsOnly, Category = "Attack Range", meta = (ClampMin = "0"))
	float AttackRangeLingerTime = 0.15f;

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

	void LockAim();
	void UnlockAim();

	/** 무기의 bApplyRootMotion이 false면 콤보 동안 루트 모션을 무시하고, 끝나면 이전 모드로 되돌린다. */
	void SuppressRootMotion();
	void RestoreRootMotion();
	bool bRootMotionSuppressed = false;
	TEnumAsByte<ERootMotionMode::Type> PreviousRootMotionMode = ERootMotionMode::RootMotionFromMontagesOnly;

	/** 지금 섹션(Step)에 맞는 몽타주 재생 속도를 정한다. 피니시면 FinisherAttackSpeed, 아니면 1 */
	void ApplyStepPlayRate(const FWeaponComboStep& Step);

	TWeakObjectPtr<class UAbilityTask_ApplyRootMotionConstantForce> StepDashTask;

	/** 그 타의 공격 범위를 보인다(이전 표시는 지운다) */
	/** 이 타의 SwingFeedback을 판정 범위 가운데 바닥에서 범위 크기에 맞춰 재생한다 (판정 시각마다, 맞든 안 맞든) */
	void PlaySwingFeedback(const FWeaponComboStep& Step) const;

	void ShowAttackRange(const FWeaponComboStep& Step);
	void HideAttackRange();

	UPROPERTY(Transient)
	TObjectPtr<AEnemyTelegraphAct> AttackRange;

	// ---- 타별 애니메이션 모드 ----

	/** CurrentStepIndex 타의 애니메이션을 재생하고 판정·다음 타 타이머를 건다 */
	void PlayStepAnimation();

	/** 예약된(또는 지금 들어온) 입력으로 다음 타를 시작한다. 시작했으면 true */
	bool AdvanceToNextStep(float AimYaw);

	void OnStepHitTimer();
	void OnStepNextTimer();

	UFUNCTION()
	void OnStepMontageFinished();

	void ClearStepTimers();

	bool bStepAnimMode = false;
	/** NextTime이 지났다: 이제 들어오는 입력은 예약하지 않고 바로 다음 타로 넘어간다 */
	bool bStepNextWindowOpen = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> StepMontage;

	TWeakObjectPtr<class UAbilityTask_PlayMontageAndWait> StepMontageTask;

	FTimerHandle StepHitTimer;
	FTimerHandle StepNextTimer;

	FTimerHandle AttackRangeTimer;

	int32 CurrentStepIndex = 0;
	bool bNextStepQueued = false;
	bool bAimLocked = false;
	/** 예약된 다음 타의 방향 (클릭 순간의 조준 Yaw) */
	float QueuedAimYaw = 0.f;
};
