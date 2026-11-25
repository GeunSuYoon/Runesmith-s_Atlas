#include "GAS/StatAttrSet.h"

#include "GameplayEffectExtension.h"

UStatAttrSet::UStatAttrSet()
{
	// InitStatsTable에 행이 없어도 피니시가 정상 속도로 재생되도록 초깃값을 둔다.
	InitFinisherAttackSpeed(1.f);
}

void UStatAttrSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);
	// T009: Shield가 바뀌면 UpdateShieldedTag(NewValue).
}

void UStatAttrSet::UpdateShieldedTag(float NewShield)
{
	// T009: 헤더 계약대로 구현한다.
}

void UStatAttrSet::SendStatEvent(const FGameplayTag& EventTag, float Magnitude, AActor* InstigatorActor) const
{
	// T009: 헤더 계약대로 구현한다.
}

void UStatAttrSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute()
		|| Attribute == GetShieldAttribute()
		|| Attribute == GetAttackPowerAttribute()
		|| Attribute == GetMoveSpeedAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetDamageReductionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, 1.f);
	}
}

void UStatAttrSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		const float IncomingDamage = GetDamage();
		SetDamage(0.f);

		if (IncomingDamage <= 0.f)
		{
			return;
		}

		const float Absorbed = FMath::Min(GetShield(), IncomingDamage);
		SetShield(GetShield() - Absorbed);

		const float Remaining = IncomingDamage - Absorbed;
		if (Remaining > 0.f)
		{
			SetHealth(FMath::Clamp(GetHealth() - Remaining, 0.f, GetMaxHealth()));
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		SetHealth(FMath::Min(GetHealth(), GetMaxHealth()));
	}
}
