#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemyHazardGA.generated.h"

class AEnemyHazardAct;

/**
 * 바닥 장판을 까는 적 공격 (M3-1, 본문 T033). 광산 거대 거미의 거미집 패턴(밟으면 감속)이 이 클래스 BP다.
 * 회랑 향로 망령의 저주 장판(추가 목표)도 같은 클래스에 다른 장판 BP로 만든다.
 *
 * 동작 계약 (StartAttack)
 * 1. WindupTime 동안 기다린다(조준 고정·경로 표시는 기반 클래스가 한다. GetTelegraphShape = 첫 장판 자리의 정사각형).
 *    준비가 끝나는 순간 EndWindup().
 * 2. 첫 장판 자리 = 액터 위치 + AttackDirection × GetCastDistance() (지면 높이는 액터 발밑: 캡슐 반높이만큼 내린 Z).
 *    HazardCount개를 스폰한다: 첫 번째는 그 자리, 나머지는 그 자리 중심 HazardScatterRadius 안 무작위(FMath, 시드 무관).
 *    HazardClass를 지연 스폰 → InitializeHazard(주인 ASC, TargetEffects, 이 GA의 HazardLifeSpanOverride) → FinishSpawning.
 *    HazardClass가 없으면 경고 로그만 남긴다.
 * 3. 같은 주인이 깐 장판이 MaxActiveHazards를 넘으면 가장 오래된 것부터 Destroy한다(0이면 제한 없음). 깐 장판은 약한 참조 배열로 기억한다.
 * 4. RecoveryTime 뒤 FinishAttack. 장판은 어빌리티가 끝나도 남는다(자기 수명으로 사라진다).
 *
 * - 이 GA 자신은 ApplyHitToTarget을 쓰지 않는다(장판이 효과를 건다). DamageEffect·SelfEffectsOnHit은 쓰지 않는다.
 * - GetCastDistance: 조준을 고정한 순간의 목표 거리를 [0, CastRange]로 자른 값.
 *   고정 전이면 지금 목표 거리, 목표가 없으면 CastRange.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemyHazardGA : public UEnemyAttackGA
{
	GENERATED_BODY()

protected:
	virtual void StartAttack() override;
	virtual bool GetTelegraphShape(float& OutStart, float& OutLength, float& OutWidth) const override;

	/** 장판을 깐다 (2단계) */
	void SpawnHazards();

	/** 첫 장판까지의 거리 */
	float GetCastDistance() const;

	/** 깔 장판 (AEnemyHazardAct BP, 예: BP_Enemy_GiantSpider_Web) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard")
	TSubclassOf<AEnemyHazardAct> HazardClass;

	/** 한 번에 까는 장판 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard", meta = (ClampMin = "1"))
	int32 HazardCount = 1;

	/** 두 번째부터의 장판이 흩어지는 반경(cm, 첫 장판 자리 중심) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard", meta = (ClampMin = "0"))
	float HazardScatterRadius = 250.f;

	/** 첫 장판을 놓을 수 있는 최대 거리(cm). 목표가 더 멀면 이 거리에 놓는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard", meta = (ClampMin = "0"))
	float CastRange = 900.f;

	/** 0보다 크면 장판 BP의 수명 대신 이 값(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard", meta = (ClampMin = "0"))
	float HazardLifeSpanOverride = 0.f;

	/** 같은 주인이 동시에 둘 수 있는 장판 수. 넘으면 오래된 것부터 지운다. 0이면 제한 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Hazard", meta = (ClampMin = "0"))
	int32 MaxActiveHazards = 4;

private:
	// GetTelegraphShape runs at aim lock. The base class stores the square's length separately.
	mutable float LockedCastDistance = 0.f;
	TArray<TWeakObjectPtr<AEnemyHazardAct>> ActiveHazards;
};
