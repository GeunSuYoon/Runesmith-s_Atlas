#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemyChargeGA.generated.h"

/**
 * 적 직선 돌진 (M2-4, 본문 T016). 광산 벌레(웅크린 뒤 돌진), 광산 박쥐(돌진 + 타격 시 회복), 광산 거미(짧은 몸통 박치기).
 * 보스 직선 돌진(M3-1)도 이 클래스 BP로 만든다.
 *
 * 동작 계약 (StartAttack)
 * 1. 준비: WindupTime 동안 이동 입력 없음. 준비 중 뒷걸음은 기반 클래스(UEnemyAttackGA "Windup")가 한다.
 *    돌진 직전 EndWindup()(뒷걸음 정지 + bReaimAfterWindup이면 재조준).
 *    bShowWindupTelegraph면 OnChargeWindup(BP: 웅크림·경고 표시).
 * 2. 돌진: ChargeDistance / ChargeDuration 속도로 AttackDirection을 따라 이동한다(T041).
 *    거리는 조준을 고정할 때 정한 길이(경로 표시) 그대로다: 도착점 = GetAttackOrigin() + AttackDirection × 이동 거리.
 *    캐릭터 이동 컴포넌트의 RootMotionSource_MoveToForce(지금 위치 → 도착점, 수평, 중력 유지)로 움직여서
 *    프레임 시간·마찰과 상관없이 도착점에서 멈춘다. 도착(ChargeArriveTolerance 안)으로 돌진을 끝내며,
 *    막혀서 도착하지 못하면 예정 시간 + ChargeTimeoutGrace 뒤 끝낸다.
 *    매 틱(0.02초 타이머) 접촉 반지름(캡슐 반지름 + ContactRadiusBonus) 구 오버랩으로 닿은 대상에 ApplyHitToTarget
 *    (대상마다 한 번). bStopOnFirstHit면 첫 대상을 맞히면 돌진을 끝낸다.
 *    정면 WallCheckDistance 앞이 WorldStatic으로 막히면 멈춘다.
 *    경로 표시 = 접촉 구가 쓸고 지나가는 범위(−접촉 반지름부터 이동 거리 + 2 × 접촉 반지름, 폭 2 × 접촉 반지름).
 * 3. 돌진이 끝나면(도착·명중·벽·시간) 루트 모션을 지우고 RecoveryTime 뒤 FinishAttack.
 * 취소되면(경직·기절) 루트 모션을 바로 지운다.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemyChargeGA : public UEnemyAttackGA
{
	GENERATED_BODY()

protected:
	virtual void StartAttack() override;
	virtual void ApplyEnemyData(const FEnemyDataRow& Data) override;
	virtual bool GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const override;
	virtual bool KeepTelegraphAfterWindup() const override { return true; }
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	void BeginCharge();
	void TickCharge();
	void EndCharge();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack")
	void OnChargeWindup();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack")
	void OnChargeStarted();

	/** 돌진 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float ChargeDistance = 600.f;

	/** 돌진 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0.01"))
	float ChargeDuration = 0.4f;

	/** 접촉 판정 반지름 = 캡슐 반지름 + 이 값(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float ContactRadiusBonus = 20.f;

	/** 첫 대상을 맞히면 돌진을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge")
	bool bStopOnFirstHit = true;

	/** 정면 벽 확인 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float WallCheckDistance = 60.f;

	/** 켜면 돌진 거리를 목표까지 + ChargeOvershoot로 줄인다(최대 ChargeDistance, 속도는 그대로). 끄면 항상 ChargeDistance */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge")
	bool bLimitChargeToTarget = true;

	/** 목표를 지나쳐 더 달리는 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float ChargeOvershoot = 150.f;

	/** 준비 동안 OnChargeWindup을 부른다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge")
	bool bShowWindupTelegraph = true;

	/** 도착점에서 이 거리(cm) 안에 들어오면 도착으로 보고 돌진을 끝낸다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float ChargeArriveTolerance = 5.f;

	/** 막혀서 도착하지 못할 때 예정 돌진 시간 뒤 더 기다리는 시간(초). 지나면 돌진을 끝낸다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Charge", meta = (ClampMin = "0"))
	float ChargeTimeoutGrace = 0.1f;

	/** 접촉 판정 반지름 = 캡슐 반지름 + ContactRadiusBonus (cm) */
	float GetContactRadius() const;

private:
	FTimerHandle ChargeTickTimer;
	double ChargeEndTime = 0.0;
	/** 돌진 기준 위치(경로 표시 원점 = GetAttackOrigin)와 계획 이동 거리. 도착 판정과 진단 로그(달린 거리·멈춘 이유)에 쓴다 */
	FVector ChargeStartLocation = FVector::ZeroVector;
	float PlannedChargeLength = 0.f;
	uint16 RootMotionSourceId = 0;
	bool bCharging = false;
};
