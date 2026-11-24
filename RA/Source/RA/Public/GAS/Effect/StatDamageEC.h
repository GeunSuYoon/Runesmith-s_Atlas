#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "StatDamageEC.generated.h"

/**
 * 공용 피해 계산.
 * 최종 피해 = 공격자 AttackPower × SetByCaller.DamageMultiplier × (1 - 대상 DamageReduction)
 * 대상이 State.Dodging이면 피해 0. 결과는 대상의 메타 속성 Damage에 더한다.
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
