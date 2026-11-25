#pragma once

#include "CoreMinimal.h"
#include "Rune/RuneEffectAct.h"
#include "RuneBurstAct.generated.h"

/**
 * 한 번 터지는 범위 효과 (M2-1). 예: 파쇄 3중첩 전방 충격파, 수호 2중첩 방어막 파괴 피해, 불꽃 3중첩 화염 폭발.
 *
 * 동작 계약
 * 1. BeginPlay에서 OnRuneEffectStarted 뒤 액터 위치를 중심으로 반경 Radius(레벨 = 중첩) 안의 Pawn·WorldDynamic 액터를 겹침 검사한다.
 * 2. ConeHalfAngle > 0이면 액터 정면(GetActorForwardVector) 기준 그 반각 안의 대상만 남긴다. 0이면 원형.
 * 3. IsValidEffectTarget을 통과하고 Context.AffectedActors에 없는 대상마다 Effect를 ApplyEffectToTarget으로 적용하고 OnRuneEffectApplied를 부른다.
 * 4. 효과를 적용한 뒤 DestroyDelay(초, 연출 시간) 뒤 사라진다. EffectLifeSpan은 쓰지 않는다.
 * 대상 수는 MaxTargets(0 = 제한 없음)까지, 가까운 순서로 고른다.
 */
UCLASS(abstract, Blueprintable)
class RA_API ARuneBurstAct : public ARuneEffectAct
{
	GENERATED_BODY()

public:
	ARuneBurstAct();

protected:
	virtual void BeginPlay() override;

	/** 범위 안 대상을 찾아 효과를 적용한다. */
	void Burst();

	/** 대상에게 적용할 GE (보통 UStatDamageEC 피해 GE) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Burst")
	TSubclassOf<UGameplayEffect> Effect;

	/** 반경 (cm). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Burst")
	FScalableFloat Radius;

	/** 0보다 크면 정면 부채꼴의 반각(도). 0이면 원형 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Burst", meta = (ClampMin = "0", ClampMax = "180"))
	float ConeHalfAngle = 0.f;

	/** 최대 대상 수. 0이면 제한 없음. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Burst")
	FScalableFloat MaxTargets;

	/** 터진 뒤 사라지기까지 (초, 연출용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Burst", meta = (ClampMin = "0"))
	float DestroyDelay = 1.f;
};
