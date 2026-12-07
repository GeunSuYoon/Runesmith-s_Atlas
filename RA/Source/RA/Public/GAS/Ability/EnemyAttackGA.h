#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimEnums.h"
#include "GameplayTagContainer.h"
#include "Data/FeedbackData.h"
#include "EnemyAttackGA.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class AEnemyTelegraphAct;
struct FEnemyDataRow;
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

	/** 공격 방향을 다시 정하고 그쪽으로 돌린다 (돌진 직전 재조준 등). 0 벡터면 무시 */
	void SetAttackDirection(const FVector& NewDirection);

	/**
	 * 주인 적의 데이터 테이블 행(AEnemyChar::GetEnemyData)으로 공격 수치를 덮어쓴다. 활성화마다 부르며 행이 없으면 부르지 않는다.
	 * 파생 클래스는 Super를 부른 뒤 자기 수치(돌진 거리·근접 범위·투사체 속도 등)를 덮어쓴다.
	 */
	virtual void ApplyEnemyData(const FEnemyDataRow& Data);

	/**
	 * 공격 경로 범위(적 앞쪽 Start부터 Length, 폭 Width, cm). 표시할 범위가 없으면 false.
	 * 조준을 고정하는 순간(뒷걸음이 끝나 멈춘 때) 한 번 부르며, 그 결과가 이번 공격의 범위가 된다(GetLockedAttackLength).
	 */
	virtual bool GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const { return false; }

public:
	// ---- 패턴 선택 (M3-1) ----
	// 공격 GA가 여럿인 적(보스)은 모두 Ability.EnemyAttack을 가진다. UEnemyAttackBTT는 그중 지금 쓸 수 있고(CanActivateAbility)
	// 목표 거리가 [PatternMinRange, PatternMaxRange] 안인 것 하나를 PatternWeight 비중으로 골라 그것만 활성화한다.
	// 공격이 하나뿐인 일반 적은 기본값(비중 1, 거리 제한 없음)이라 예전과 같다.

	/** 목표까지 수평 거리(캡슐 중심 간)가 이 패턴의 거리 조건 안인가. PatternMaxRange <= 0이면 위쪽 제한 없음 */
	bool IsPatternInRange(float Distance) const { return Distance >= PatternMinRange && (PatternMaxRange <= 0.f || Distance <= PatternMaxRange); }

	float GetPatternWeight() const { return PatternWeight; }

protected:
	/** 패턴 선택 비중 (0이면 고르지 않는다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Pattern", meta = (ClampMin = "0"))
	float PatternWeight = 1.f;

	/** 이 거리(cm)보다 가까우면 고르지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Pattern", meta = (ClampMin = "0"))
	float PatternMinRange = 0.f;

	/** 이 거리(cm)보다 멀면 고르지 않는다. 0이면 제한 없음(적의 AttackRange 안이면 고른다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Pattern", meta = (ClampMin = "0"))
	float PatternMaxRange = 0.f;

	/**
	 * 주인 체력 비율(Health / MaxHealth)이 이 값 이하일 때만 쓸 수 있다(CanActivateAbility). 1이면 늘 쓸 수 있다.
	 * 보스의 체력 절반 이하 패턴(소환 등)에 쓴다 (M3-1).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Pattern", meta = (ClampMin = "0", ClampMax = "1"))
	float PatternMaxHealthRatio = 1.f;

	/**
	 * 켜면(기본) 활성화마다 적의 EnemyData 행(FEnemyDataRow)의 공격 수치로 이 GA 값을 덮어쓴다(ApplyEnemyData).
	 * 행 하나에 공격 수치가 한 벌뿐이므로 공격 GA가 여럿인 적(보스)은 끄고 GA BP 기본값으로 수치를 둔다 (M3-1).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Pattern")
	bool bApplyEnemyDataAttack = true;

	/** true면 준비가 끝나도(EndWindup) 경로 표시를 남긴다(돌진: 돌진이 끝날 때 HideTelegraph) */
	virtual bool KeepTelegraphAfterWindup() const { return false; }

	void HideTelegraph();

	/** 이번 활성화에 정한 뒷걸음 거리(cm) */
	float GetPlannedBackstep() const { return PlannedBackstep; }

	/** 조준을 고정한 순간 GetTelegraphShape로 정한 길이(cm). 아직 고정 전이거나 범위가 없으면 음수 */
	float GetLockedAttackLength() const { return LockedAttackLength; }

	/**
	 * 판정 기준 위치(T041). 조준을 고정했고 bReaimAfterWindup이 꺼져 있으면 고정 순간의 주인 위치(캡슐 중심, 경로 표시 원점 바로 위),
	 * 아니면 지금 주인 위치. 근접 스윕 시작·투사체 발사·돌진 도착점은 이 값 + GetAttackDirection()으로 정해서
	 * 남은 준비 동안 주인이 밀리거나(모션 루트 모션 등) 돌아가도 판정이 경로 표시와 같다.
	 */
	FVector GetAttackOrigin() const;

	/** 지금 주인 위치가 GetAttackOrigin()에서 수평으로 벗어난 거리(cm, 진단 로그용) */
	float GetDriftFromAttackOrigin() const;

	/** 공격 경로 표시 액터 클래스(BP_Enemy_Telegraph). 비우면 표시하지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Telegraph")
	TSubclassOf<AEnemyTelegraphAct> TelegraphClass;

	/**
	 * 준비(WindupTime)가 끝나는 순간 파생 클래스가 부른다: 아직 조준을 고정하지 않았으면 지금 고정하고(LockAimAndShowTelegraph),
	 * 뒷걸음을 멈추고, bReaimAfterWindup이면 목표의 지금 위치로 재조준한다.
	 */
	void EndWindup();

	/**
	 * 준비 중 뒷걸음 (모든 적 공격 공통, "거리를 잰 뒤 공격"). 활성화 순간 목표까지 거리를 재서 한 번만 정한다:
	 * 뒷걸음 = WindupBackstepDistance + (거리 < MinAttackStartDistance면 CloseBackstepDistance), 최대 MaxWindupBackstep.
	 * BackstepTime(0이면 WindupTime 전체) 동안 목표 → 자신 방향으로 물러나며 목표를 바라보고(루트 모션, 벽에 막힌다),
	 * 남은 준비 시간(WindupTime − BackstepTime)은 제자리에서 멈췄다가 공격한다(공격 전 딜레이). 공격 후 딜레이는 RecoveryTime.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup", meta = (ClampMin = "0"))
	float WindupBackstepDistance = 0.f;

	/** 목표가 이보다 가까우면 CloseBackstepDistance만큼 더 물러난 뒤 공격한다(cm). 0이면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup", meta = (ClampMin = "0"))
	float MinAttackStartDistance = 0.f;

	/** 목표가 MinAttackStartDistance보다 가까울 때 한 번 더 물러나는 고정 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup", meta = (ClampMin = "0"))
	float CloseBackstepDistance = 0.f;

	/** 준비 동안 물러나는 최대 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup", meta = (ClampMin = "0"))
	float MaxWindupBackstep = 300.f;

	/** 뒷걸음에 쓰는 시간(초). 0이거나 WindupTime보다 크면 WindupTime 전체. 남은 준비 시간은 멈춤 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup", meta = (ClampMin = "0"))
	float BackstepTime = 0.f;

	/** 공격 전 딜레이(초): 준비(WindupTime, 뒷걸음 포함)가 끝난 뒤 제자리에서 멈췄다가 공격한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Timing", meta = (ClampMin = "0"))
	float PreAttackDelay = 0.f;

	/** 공격 후 딜레이(초): RecoveryTime 뒤 이만큼 더 멈춘 다음 어빌리티가 끝난다(다음 행동까지의 틈) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Timing", meta = (ClampMin = "0"))
	float PostAttackDelay = 0.f;

	/** 활성화부터 판정(돌진·발사·휘두르기)까지 = WindupTime + PreAttackDelay. 파생 클래스가 준비 타이머에 쓴다 */
	float GetTimeBeforeAttack() const { return WindupTime + PreAttackDelay; }

	/** 판정이 끝난 뒤 어빌리티 종료까지 = RecoveryTime + PostAttackDelay. 파생 클래스가 회복 타이머에 쓴다 */
	float GetTimeAfterAttack() const { return RecoveryTime + PostAttackDelay; }

	/**
	 * 켜면 준비가 끝나는 순간(돌진·발사·휘두르기 직전) 목표의 지금 위치로 다시 조준한다.
	 * 기본 false: 공격 방향은 경로 표시가 나오는 순간(뒷걸음이 끝나 멈춘 때, 뒷걸음이 없으면 활성화 순간) 고정된다
	 * (2026-11-26 사용자 결정, 표시와 실제 공격이 같아야 한다).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Windup")
	bool bReaimAfterWindup = false;

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack")
	void OnAttackStarted();

	/**
	 * 준비가 끝나 공격이 나가는 순간 피드백 (M3-2, 본문 T036). EndWindup에서 한 번(돌진 시작·발사·휘두르기), 위치·회전 = 주인.
	 * 보스 돌진처럼 강한 공격에만 셰이크를 넣는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Feedback")
	FImpactFeedback AttackFeedback;

	/** 대상을 맞혔을 때 피드백 (M3-2, 본문 T036). ApplyHitToTarget이 성공할 때(OnAttackHit과 같은 때), 위치 = 대상 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Feedback")
	FImpactFeedback HitFeedback;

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

	/**
	 * 공격 모션 (선택, 연출용). 몽타주면 그대로, 애니메이션 시퀀스면 AttackAnimSlot 슬롯의 동적 몽타주로 재생한다
	 * (몽타주 에셋을 따로 만들지 않아도 된다). 활성화 뒤 AttackAnimDelay초에 AttackAnimPlayRate 배속으로 재생한다.
	 * 판정은 시간(WindupTime 등)으로 하므로, 휘두르는 순간이 판정 시각에 오도록 지연·배속을 맞춘다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation", meta = (DisplayName = "Attack Animation"))
	TObjectPtr<UAnimSequenceBase> AttackMontage;

	/** 시퀀스를 재생할 애님 그래프 슬롯 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation")
	FName AttackAnimSlot = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation", meta = (ClampMin = "0.01"))
	float AttackAnimPlayRate = 1.f;

	/** 활성화 뒤 모션을 시작하기까지(초). 0이면 바로 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation", meta = (ClampMin = "0"))
	float AttackAnimDelay = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation")
	bool bStopMontageOnEnd = true;

	/**
	 * 공격 모션의 루트 모션을 무시한다(M3-4). 엔진은 몽타주 루트 모션이 있으면 돌진·뒷걸음 루트 모션 소스를 무시하고
	 * 애니메이션 이동량으로 속도를 덮어써서, 돌진이 경로 표시의 일부만 갔다. 모션을 재생하는 동안 애님 인스턴스의
	 * RootMotionMode를 IgnoreRootMotion으로 두고 어빌리티가 끝나면 되돌린다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Animation")
	bool bIgnoreAnimRootMotion = true;

	/** 이번 공격에서 이미 맞은 대상 (ActivateAbility에서 비운다) */
	TSet<TWeakObjectPtr<AActor>> HitActors;

	/** 공격 단계 타이머 (파생 클래스 공용) */
	FTimerHandle PhaseTimer;

private:
	/**
	 * 움직임을 멈춘 뒤 공격 직전(2026-11-26 사용자 결정): 목표의 지금 위치로 방향을 고정하고 GetTelegraphShape 범위를
	 * UEnemyTelegraphSubsys로 그 자리에 스폰한다(적에게 붙이지 않는다). 뒷걸음이 있으면 뒷걸음이 끝날 때, 없으면 활성화 순간 부른다.
	 * 한 활성화에 한 번만 동작한다.
	 */
	void LockAimAndShowTelegraph();

	UPROPERTY(Transient)
	TObjectPtr<AEnemyTelegraphAct> Telegraph;

	float PlannedBackstep = 0.f;
	float LockedAttackLength = -1.f;
	/** 조준을 고정한 순간의 주인 위치(GetAttackOrigin) */
	FVector LockedOrigin = FVector::ZeroVector;
	bool bAimLocked = false;
	double ActivationTime = 0.0;
	FTimerHandle AimLockTimer;

	void PlayAttackAnimation();
	void StartWindupBackstep();
	void StopWindupBackstep();

	uint16 BackstepSourceId = 0;

	/** 지금 재생 중인 공격 몽타주(에셋 또는 동적 몽타주). 끝날 때 멈춘다 */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage;

	FTimerHandle AnimTimer;
	bool bRootMotionSuppressed = false;
	TEnumAsByte<ERootMotionMode::Type> PreviousRootMotionMode = ERootMotionMode::RootMotionFromMontagesOnly;
	FVector AttackDirection = FVector::ForwardVector;
	double LastEndTime = -1.0e9;

	/** 이번 활성화에 AttackFeedback을 재생했는가 (EndWindup이 두 번 불려도 한 번만) */
	bool bAttackFeedbackPlayed = false;
};
