#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemyProjectileGA.generated.h"

class AEnemyProjectileAct;

/**
 * 적 투사체 공격 (M2-4, 본문 T016). 거미줄 거미(직선 거미줄 → 맞으면 감속). 회랑 석상 원거리(추가 목표)도 이 클래스 BP로 만든다.
 *
 * 동작 계약 (StartAttack)
 * 1. WindupTime 기다린다.
 * 2. ProjectileClass를 GetAttackOrigin()(조준 고정 위치) + AttackDirection × SpawnForwardOffset + Z SpawnHeight에 AttackDirection 방향으로
 *    지연 스폰 → InitializeProjectile(this) → FinishSpawning. 맞힐 때 투사체가 이 어빌리티의 ApplyHitToTarget을 부른다
 *    (어빌리티가 이미 끝났어도 인스턴스는 액터당 하나라 유효하다. 무효면 투사체가 아무것도 하지 않는다).
 *    한 번 쏠 때 HitActors를 비운다(투사체 하나가 한 대상만 맞히면 충분).
 *    경로 표시 = 투사체 구(반지름 R)가 쓸고 지나가는 범위(SpawnForwardOffset − R부터 비행 거리 + 2R, 폭 2R).
 * 3. RecoveryTime 뒤 FinishAttack.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemyProjectileGA : public UEnemyAttackGA
{
	GENERATED_BODY()

public:
	/** 투사체가 대상에 닿았을 때 부른다. ApplyHitToTarget 결과를 돌려준다 */
	bool HandleProjectileHit(AActor* Target);

protected:
	virtual void StartAttack() override;
	virtual void ApplyEnemyData(const FEnemyDataRow& Data) override;
	virtual bool GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const override;

	void FireProjectile();

	/** 투사체가 날아가는 최대 거리(cm): ProjectileMaxDistanceOverride > 0이면 그 값, 아니면 투사체 BP의 MaxDistance */
	float GetFlightDistance() const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Projectile")
	TSubclassOf<AEnemyProjectileAct> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Projectile", meta = (ClampMin = "0"))
	float SpawnForwardOffset = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Projectile")
	float SpawnHeight = 0.f;

	/** 0보다 크면 발사한 투사체의 속도·최대 거리를 덮어쓴다(적 데이터 행 ProjectileSpeed·ProjectileMaxDistance). 0이면 투사체 BP 값 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Projectile", meta = (ClampMin = "0"))
	float ProjectileSpeedOverride = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Projectile", meta = (ClampMin = "0"))
	float ProjectileMaxDistanceOverride = 0.f;
};
