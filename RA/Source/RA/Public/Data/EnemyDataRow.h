#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EnemyDataRow.generated.h"

/**
 * 적 한 종의 수치 한 줄 (2026-11-26 사용자 결정: 적 데이터는 데이터 테이블로 관리).
 * 적 BP의 AEnemyChar::EnemyData(테이블 + 행 이름)가 이 행을 가리키면, BeginPlay에서 능력치·AI 거리·피격 반응을,
 * 공격 GA가 활성화될 때 공격 수치를 이 행 값으로 덮어쓴다. 행이 없으면 BP 기본값을 그대로 쓴다.
 * 원본 CSV는 Content/RA/Data/<맵 번호>_<던전>/EnemyData.csv (GenerateRules 1.3). 행 이름 = 적 이름(MineWorm 등).
 * 에셋 연결(메시·BT·공격 GA 클래스·드롭 테이블·공격 모션)은 BP에 남기고, 숫자만 여기 둔다.
 * 한 적이 공격을 여러 개 가지면(보스) 이 행의 공격 수치는 모든 공격 GA에 같이 들어간다 — 그때는 공격별 행을 따로 둔다.
 */
USTRUCT(BlueprintType)
struct RA_API FEnemyDataRow : public FTableRowBase
{
	GENERATED_BODY()

	// ---- 능력치 (UStatAttrSet 기본값. Health = MaxHealth로 시작) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat", meta = (ClampMin = "1"))
	float MaxHealth = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat", meta = (ClampMin = "0"))
	float AttackPower = 10.f;

	/** 받는 피해 감소 (0~1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat", meta = (ClampMin = "0", ClampMax = "1"))
	float DamageReduction = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat", meta = (ClampMin = "0"))
	float MoveSpeed = 300.f;

	// ---- AI (AEnemyChar) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float DetectRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float LoseTargetRadius = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float AttackRange = 200.f;

	/** BT 물러나기(TooClose) 거리. 0이면 끔 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float RetreatDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float KeepDistance = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0"))
	float OrbitDistance = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	float OrbitAngleStep = 60.f;

	// ---- 피격 반응 (UHitReactComp) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit React", meta = (ClampMin = "0"))
	float StaggerDuration = 0.4f;

	/** 피격 후 역경직(행동 금지) 시간 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit React", meta = (ClampMin = "0"))
	float HitRecoveryDuration = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit React", meta = (ClampMin = "0"))
	float PushDistance = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit React", meta = (ClampMin = "0.01"))
	float PushDuration = 0.15f;

	// ---- 공격 공통 (UEnemyAttackGA) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.f;

	/** 준비 시간(뒷걸음 포함) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float WindupTime = 0.4f;

	/** 공격 전 딜레이: 준비 뒤 멈춤 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float PreAttackDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float RecoveryTime = 0.5f;

	/** 공격 후 딜레이: 회복 뒤 멈춤 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float PostAttackDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float Cooldown = 1.f;

	// ---- 준비 중 뒷걸음 ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windup", meta = (ClampMin = "0"))
	float WindupBackstepDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windup", meta = (ClampMin = "0"))
	float MinAttackStartDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windup", meta = (ClampMin = "0"))
	float CloseBackstepDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windup", meta = (ClampMin = "0"))
	float MaxWindupBackstep = 300.f;

	/** 0이면 WindupTime 전체 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windup", meta = (ClampMin = "0"))
	float BackstepTime = 0.f;

	// ---- 공격 모션 ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float AttackAnimDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.01"))
	float AttackAnimPlayRate = 1.f;

	/**
	 * 공격 중 애니메이션 루트 모션 무시 (UEnemyAttackGA::bIgnoreAnimRootMotion, M3-4). true면 돌진·뒷걸음이 표시 길이대로 간다.
	 * false면 몽타주의 루트 모션이 루트 모션 소스를 덮어써 돌진이 애니메이션 속도로만 움직인다
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	bool bIgnoreAnimRootMotion = true;

	// ---- 돌진 (UEnemyChargeGA) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0"))
	float ChargeDistance = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.01"))
	float ChargeDuration = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0"))
	float ChargeOvershoot = 150.f;

	// ---- 근접 (UEnemyMeleeGA) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float MeleeHitRange = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float MeleeHitRadius = 60.f;

	// ---- 투사체 (AEnemyProjectileAct) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float ProjectileSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float ProjectileMaxDistance = 1000.f;
};
