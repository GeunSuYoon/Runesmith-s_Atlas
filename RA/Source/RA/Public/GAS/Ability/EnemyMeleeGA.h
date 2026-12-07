#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemyMeleeGA.generated.h"

/**
 * 적 근접 공격 (M2-4, 본문 T016). 광석 딱정벌레 등. 보스 근접 패턴(M3-1)도 이 클래스 BP로 만든다.
 *
 * 동작 계약 (StartAttack)
 * 1. WindupTime 기다린다.
 * 2. 판정: 시작 = GetAttackOrigin()(조준 고정 위치) + AttackDirection × HitForwardOffset, 끝 = 시작 + AttackDirection × HitRange,
 *    HitRadius 구 SweepMultiByObjectType(Pawn·WorldDynamic, 자신 제외) → 맞은 액터마다 ApplyHitToTarget. bDrawDebugHit면 캡슐을 그린다.
 *    경로 표시(GetTelegraphShape) = 스윕이 쓸고 지나가는 범위(HitForwardOffset − HitRadius부터 HitRange + 2 × HitRadius, 폭 2 × HitRadius).
 * 3. RecoveryTime 기다린 뒤 FinishAttack.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemyMeleeGA : public UEnemyAttackGA
{
	GENERATED_BODY()

protected:
	virtual void StartAttack() override;
	virtual void ApplyEnemyData(const FEnemyDataRow& Data) override;
	virtual bool GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const override;

	void PerformHit();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hit", meta = (ClampMin = "0"))
	float HitForwardOffset = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hit", meta = (ClampMin = "0"))
	float HitRange = 120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hit", meta = (ClampMin = "0"))
	float HitRadius = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "Debug")
	bool bDrawDebugHit = false;
};
