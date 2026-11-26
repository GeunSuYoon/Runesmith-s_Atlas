#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "EnemyAttackGA.generated.h"

class UAnimMontage;
class UGameplayEffect;
class UAbilitySystemComponent;

/** 대상 또는 자신에게 거는 추가 GE 하나 + SetByCaller 수치 */
USTRUCT(BlueprintType)
struct RA_API FEnemyAttackEffect
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TSubclassOf<UGameplayEffect> Effect;

	/** SetByCaller 수치 (예: SetByCaller.Duration = 2 → 거미줄 감속 2초, SetByCaller.Magnitude = 1 → 박쥐 회복 1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TMap<FGameplayTag, float> SetByCallerMagnitudes;
};

/**
 * 적 공격 어빌리티 기반 (M2-4, 본문 T016). 적 한 종의 공격 = 이 계열 BP 하나(GA_Enemy_<이름>_<공격>)를 StartupAbilities에 넣는다.
 * 애님 노티파이 없이 시간(WindupTime·RecoveryTime)으로 진행해서 적 애니메이션이 없어도 동작한다. 몽타주는 연출용(선택)이다.
 *
 * 공통 기본값(생성자): InstancedPerActor, AbilityTags·ActivationOwnedTags = Ability.EnemyAttack,
 *   ActivationBlockedTags = State.Staggered, Status.Stun, Status.Knockback, State.Dead.
 *   경직·기절은 AEnemyChar·UHitReactComp가 Ability.EnemyAttack을 취소해서 끊는다.
 *
 * 공통 동작 계약
 * - CanActivateAbility: Super + 쿨다운(지난 종료 시각 + Cooldown > 지금 월드 시간이면 false).
 * - ActivateAbility: CommitAbility → 목표 방향을 정한다(GetAttackTarget()이 있으면 그쪽 수평 방향, 없으면 정면)
 *   → 그 방향으로 즉시 돌리고 AIController ClearFocus(Gameplay)(공격 중 방향 고정) → AttackMontage가 있으면 재생
 *   → OnAttackStarted(BP) → 파생 클래스 StartAttack().
 * - EndAbility: 타이머·태스크 정리, 몽타주가 재생 중이면 멈춤(StopMontageOnEnd), 종료 시각 기록. 취소여도 같다.
 * - ApplyHitToTarget(Target): 같은 공격에서 이미 맞은 대상(HitActors)이거나 RACombat::IsValidAttackTarget(Source, Target)이
 *   false면 false. 아니면 DamageEffect(SetByCaller.DamageMultiplier = DamageMultiplier) → TargetEffects 각각 → SelfEffectsOnHit 각각을
 *   이 어빌리티의 MakeOutgoingGameplayEffectSpec(레벨 = 어빌리티 레벨)으로 적용하고 OnAttackHit(BP, Target) 후 true.
 *   (박쥐 "타격 시 체력 1 회복" = SelfEffectsOnHit에 Healing 회복 GE + SetByCaller.Magnitude 1)
 * - 피해 계산은 UStatDamageEC(적 AttackPower × DamageMultiplier) 그대로다.
 * - 대상이 State.Dodging·State.Invincible이면 false(맞지 않은 것): 피해·TargetEffects(감속 등)·SelfEffectsOnHit(회복 등)를 걸지 않고
 *   HitActors에도 넣지 않는다. 돌진의 첫 명중 정지도 일어나지 않는다.
 */
UCLASS(Abstract)
class RA_API UEnemyAttackGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UEnemyAttackGA();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	/** 파생 클래스가 공격 본체를 시작한다. 끝나면 FinishAttack()을 부른다 */
	virtual void StartAttack() PURE_VIRTUAL(UEnemyAttackGA::StartAttack, );

	/** 공격을 정상 종료한다 (EndAbility, 취소 아님) */
	void FinishAttack();

	/** 대상 하나에 피해·추가 효과를 건다. 계약은 클래스 주석 */
	bool ApplyHitToTarget(AActor* Target);

	/** 공격 목표 (AEnemyChar::GetCombatTarget). 없으면 nullptr */
	AActor* GetAttackTarget() const;

	/** 활성화 순간 정한 공격 방향 (수평 단위 벡터) */
	FVector GetAttackDirection() const { return AttackDirection; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack")
	void OnAttackStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack")
	void OnAttackHit(AActor* Target);

	/** 피해 GE (보통 GE_Combat_Damage) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Damage")
	TSubclassOf<UGameplayEffect> DamageEffect;

	/** SetByCaller.DamageMultiplier. 최종 피해 = 적 AttackPower × 이 값 × (1 − 대상 피해 감소) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Damage", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.f;

	/** 맞은 대상에게 추가로 거는 GE (거미줄 감속 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Damage")
	TArray<FEnemyAttackEffect> TargetEffects;

	/** 대상을 맞힐 때마다 자신에게 거는 GE (박쥐 회복 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Damage")
	TArray<FEnemyAttackEffect> SelfEffectsOnHit;

	/** 공격 전 준비 시간(초). 파생 클래스가 쓴다(돌진 전 웅크림 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Timing", meta = (ClampMin = "0"))
	float WindupTime = 0.4f;

	/** 공격 후 회복 시간(초). 이 시간이 지나면 어빌리티가 끝난다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Timing", meta = (ClampMin = "0"))
	float RecoveryTime = 0.5f;

	/** 끝난 뒤 다시 쓸 수 있을 때까지(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Timing", meta = (ClampMin = "0"))
	float Cooldown = 1.f;

	/** 연출용 몽타주 (선택) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation")
	bool bStopMontageOnEnd = true;

	/** 이번 공격에서 이미 맞은 대상 (ActivateAbility에서 비운다) */
	TSet<TWeakObjectPtr<AActor>> HitActors;

	/** 공격 단계 타이머 (파생 클래스 공용) */
	FTimerHandle PhaseTimer;

private:
	FVector AttackDirection = FVector::ForwardVector;
	double LastEndTime = -1.0e9;
};
