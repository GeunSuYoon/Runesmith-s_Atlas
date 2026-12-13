#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Data/FeedbackData.h"
#include "HitReactComp.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UAbilitySystemComponent;

/**
 * 피격 반응 (M2-4, 본문 T014). ACombatChar가 기본 서브오브젝트로 가진다(플레이어·적 공용).
 * 모든 수치·몽타주는 BP 기본값(이 컴포넌트의 Details)에 둔다. 기본값은 모두 0/비움이라 설정하기 전에는 아무것도 하지 않는다.
 *
 * 시작 조건: 주인 ASC의 Event.Stat.Damaged (UStatAttrSet이 최종 피해 > 0일 때 보낸다).
 *   회피(State.Dodging)·무적(State.Invincible)이면 UStatDamageEC가 피해를 0으로 해서 이벤트가 오지 않는다.
 *   Payload: Instigator = 공격자, EventMagnitude = 최종 피해, InstigatorTags = 피해 GE 스펙의 에셋 태그(동적 태그 포함).
 *
 * 동작 계약 (OnDamaged)
 * 1. 주인이 죽었으면(State.Dead) 무시. Payload.InstigatorTags에 IgnoreDamageEffectTags 중 하나가 있으면 무시
 *    (기본 Effect.Hit.NoReact: 화상 같은 지속 피해 GE 에셋에 붙인다).
 * 2. 슈퍼 아머: 주인이 SuperArmorTags(기본 State.StaggerResist) 중 하나를 가지면 3~5(몽타주·경직·밀림)를 건너뛴다.
 * 3. 몽타주: HitMontage가 있으면 주인 메시의 AnimInstance로 재생한다(HitMontagePlayRate).
 * 4. 경직: StaggerDuration > 0이면 State.Staggered 루스 태그를 붙이고 그 시간 뒤 뗀다(다시 맞으면 타이머를 새로 건다,
 *    태그 개수는 1로 유지). 붙일 때 CancelAbilityTags를 가진 어빌리티를 취소한다(적: Ability.EnemyAttack, 플레이어: 비움 또는 Ability.Combo).
 * 5. 밀림: PushDistance > 0이고 주인이 SkipPushTags(기본 Status.Knockback: 돌풍 넉백 중) 중 하나도 없으면
 *    공격자 → 주인 수평 방향으로 PushDistance를 PushDuration 동안 민다(캐릭터 이동 컴포넌트의 RootMotionSource_ConstantForce 등,
 *    벽에서 멈춘다). 공격자가 없으면 주인 뒤쪽.
 * 6. 히트 스톱: HitStopDuration > 0이면 UHitStopSubsys::RequestHitStop(HitStopDuration, HitStopTimeDilation).
 * 7. 무적: InvincibleDuration > 0이면 State.Invincible을 붙이고 그 시간 뒤 뗀다. 그동안 BlinkInterval마다
 *    주인 메시(ACharacter::GetMesh) 가시성을 토글하고, 끝나면 반드시 보이게 되돌린다. BlinkInterval 0이면 깜빡이지 않는다.
 * 8. OnHitReacted(BP·델리게이트, 연출·소리용)를 부른다. 슈퍼 아머로 건너뛴 경우에도 부른다(bSuperArmor 인자).
 *
 * 룬과의 관계: Status.Stun(기절)은 적 AI가 따로 멈춘다(AEnemyChar). 기절 중 맞아도 몽타주·밀림은 그대로 한다.
 *   Status.Knockback(돌풍) 중에는 밀림만 생략한다. State.StaggerResist(수호 3중첩 등)는 경직·밀림·몽타주를 막지만
 *   히트 스톱·무적은 그대로 건다.
 * 깜빡임은 GameplayCue 대신 이 컴포넌트가 메시 가시성으로 한다(에셋 없이 동작, 수치는 여기 데이터).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHitReacted, AActor*, Attacker, float, Damage, bool, bSuperArmor);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class RA_API UHitReactComp : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitReactComp();

	/** 피격 반응이 끝났을 때(반응을 시작한 직후) 부른다 */
	UPROPERTY(BlueprintAssignable, Category = "Hit React")
	FOnHitReacted OnHitReacted;

	/** 지금 무적인지 (State.Invincible) */
	UFUNCTION(BlueprintPure, Category = "Hit React")
	bool IsInvincible() const;

	/** 적 데이터 행(FEnemyDataRow)의 피격 반응 수치로 덮어쓴다(AEnemyChar::BeginPlay) */
	void ApplyEnemyTuning(float InStaggerDuration, float InHitRecoveryDuration, float InPushDistance, float InPushDuration)
	{
		StaggerDuration = InStaggerDuration;
		AttackBlockDuration = InHitRecoveryDuration;
		PushDistance = InPushDistance;
		PushDuration = FMath::Max(InPushDuration, 0.01f);
	}

	/** 진행 중인 경직·역경직·무적·깜빡임·밀림을 모두 끝낸다(EndPlay, 오브젝트 풀에 넣고 꺼낼 때) */
	void ResetReactState();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * 피격 모션. 몽타주면 그대로, 시퀀스면 HitAnimSlot 슬롯의 동적 몽타주로 재생한다(2026-12-11, 외부 에셋 시퀀스용). 비우면 재생하지 않는다
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Montage")
	TObjectPtr<UAnimSequenceBase> HitMontage;

	/** 시퀀스를 재생할 슬롯 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Montage")
	FName HitAnimSlot = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Montage", meta = (ClampMin = "0.01"))
	float HitMontagePlayRate = 1.f;

	/** 경직 시간(초). 0이면 경직 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Stagger", meta = (ClampMin = "0"))
	float StaggerDuration = 0.f;

	/** 경직이 걸릴 때 취소할 어빌리티 태그 (적: Ability.EnemyAttack) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Stagger")
	FGameplayTagContainer CancelAbilityTags;

	/**
	 * 피격 후 역경직 시간(초, 행동 금지). 0이면 없음. 맞을 때마다(슈퍼 아머가 아닐 때) State.HitRecovery를 붙이고 이 시간 뒤 뗀다
	 * (다시 맞으면 새로 잰다). 적은 이 태그가 AEnemyChar::ActionBlockedTags에 있어 이동·공격을 모두 멈추고, 끝나면 BT가 행동을 다시 시작한다.
	 * StaggerDuration(경직: 진행 중 공격 취소·짧은 정지)보다 길게 두면 맞은 뒤 반격까지 틈이 생긴다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Stagger", meta = (ClampMin = "0", DisplayName = "Hit Recovery Duration"))
	float AttackBlockDuration = 0.f;

	/** 밀리는 거리(cm). 0이면 밀리지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Push", meta = (ClampMin = "0"))
	float PushDistance = 0.f;

	/** 밀리는 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Push", meta = (ClampMin = "0.01"))
	float PushDuration = 0.15f;

	/** 이 태그 중 하나가 있으면 밀림을 생략한다 (기본 Status.Knockback) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Push")
	FGameplayTagContainer SkipPushTags;

	/** 이 태그 중 하나가 있으면 몽타주·경직·밀림을 생략한다 (기본 State.StaggerResist) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React")
	FGameplayTagContainer SuperArmorTags;

	/** 피해 GE 스펙에 이 태그 중 하나가 있으면 반응하지 않는다 (기본 Effect.Hit.NoReact) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React")
	FGameplayTagContainer IgnoreDamageEffectTags;

	/** 히트 스톱 시간(초, 실제 시간). 0이면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Hit Stop", meta = (ClampMin = "0"))
	float HitStopDuration = 0.f;

	/** 히트 스톱 동안의 전역 시간 배율 (0.05 = 거의 멈춤) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Hit Stop", meta = (ClampMin = "0.0001", ClampMax = "1"))
	float HitStopTimeDilation = 0.05f;

	/** 피격 후 무적 시간(초). 0이면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Invincible", meta = (ClampMin = "0"))
	float InvincibleDuration = 0.f;

	/** 무적 중 메시 깜빡임 주기(초, 보임↔숨김 한 번 바뀌는 간격). 0이면 깜빡이지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Invincible", meta = (ClampMin = "0"))
	float BlinkInterval = 0.f;

	/**
	 * 반응할 때 피드백 (M3-2, 본문 T036). OnHitReacted와 같은 때(슈퍼 아머 포함), 위치 = 주인 위치, 회전 = 주인 회전.
	 * 플레이어 BP에는 셰이크(맞았을 때)를, 적 BP에는 이펙트·소리를 넣는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit React|Feedback")
	FImpactFeedback ReactFeedback;

	/** 연출용 BP 이벤트. OnHitReacted 델리게이트와 같은 때 부른다 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hit React")
	void ReceiveHitReacted(AActor* Attacker, float Damage, bool bSuperArmor);

private:
	void OnDamaged(const FGameplayEventData* Payload);

	void StartStagger();
	void EndStagger();
	void StartAttackBlock();
	void EndAttackBlock();
	void StartPush(const AActor* Attacker);
	void StartInvincible();
	void EndInvincible();
	void ToggleBlink();

	UAbilitySystemComponent* GetOwnerASC() const;

	FDelegateHandle DamagedHandle;
	FTimerHandle StaggerTimer;
	FTimerHandle AttackBlockTimer;
	bool bAttackBlockTagAdded = false;
	FTimerHandle InvincibleTimer;
	FTimerHandle BlinkTimer;
	bool bStaggerTagAdded = false;
	bool bInvincibleTagAdded = false;
};
