#include "GAS/Effect/StatDamageEC.h"

#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"

namespace
{
	struct FStatDamageCaptures
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
		DECLARE_ATTRIBUTE_CAPTUREDEF(DamageReduction);

		FStatDamageCaptures()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(UStatAttrSet, AttackPower, Source, true);
			DEFINE_ATTRIBUTE_CAPTUREDEF(UStatAttrSet, DamageReduction, Target, false);
		}
	};

	const FStatDamageCaptures& GetCaptures()
	{
		static FStatDamageCaptures Captures;
		return Captures;
	}
}

UStatDamageEC::UStatDamageEC()
{
	RelevantAttributesToCapture.Add(GetCaptures().AttackPowerDef);
	RelevantAttributesToCapture.Add(GetCaptures().DamageReductionDef);
}

void UStatDamageEC::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// 회피 중이거나 피격 후 무적(M2-4, UHitReactComp)이면 피해 0
	if (EvalParams.TargetTags
		&& (EvalParams.TargetTags->HasTag(RATags::State_Dodging) || EvalParams.TargetTags->HasTag(RATags::State_Invincible)))
	{
		return;
	}

	float AttackPower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetCaptures().AttackPowerDef, EvalParams, AttackPower);

	float DamageReduction = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetCaptures().DamageReductionDef, EvalParams, DamageReduction);
	DamageReduction = FMath::Clamp(DamageReduction, 0.f, 1.f);

	const bool bHasFixedDamage = Spec.SetByCallerTagMagnitudes.Contains(RATags::SetByCaller_Damage);
	const float FixedDamage = Spec.GetSetByCallerMagnitude(RATags::SetByCaller_Damage, false, 0.f);
	const float Multiplier = Spec.GetSetByCallerMagnitude(RATags::SetByCaller_DamageMultiplier, false, bHasFixedDamage ? 0.f : 1.f);
	const float FinalDamage = FMath::Max(0.f, (AttackPower * Multiplier + FixedDamage) * (1.f - DamageReduction));

	if (FinalDamage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UStatAttrSet::GetDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
	}
}
