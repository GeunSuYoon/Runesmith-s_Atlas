#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "StatDamageEC.generated.h"

/**
 * 공용 피해 계산. 결과는 대상의 메타 속성 Damage에 더한다.
 *   최종 피해 = (공격자 AttackPower × SetByCaller.DamageMultiplier + SetByCaller.Damage) × (1 − 대상 DamageReduction)
 * - SetByCaller.Damage(고정 피해, M2-1)가 없으면 0, DamageMultiplier가 없으면 1이다.
 *   단, Damage만 있고 DamageMultiplier가 없으면 배율은 0으로 본다(고정 피해만 주는 GE: 방어막 파괴 피해 등).
 * - 대상이 State.Dodging(회피) 또는 State.Invincible(피격 후 무적, M2-4)이면 피해 0.
 * - 주기형 GE(화상 도트)에서도 주기마다 같은 공식으로 계산한다.
 */
UCLASS()
class RA_API UStatDamageEC : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UStatDamageEC();

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
