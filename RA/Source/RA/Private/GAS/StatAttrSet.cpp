#include "GAS/StatAttrSet.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GAS/RAGameplayTags.h"
#include "GameplayEffectExtension.h"

UStatAttrSet::UStatAttrSet()
{
	// InitStatsTable에 행이 없어도 피니시가 정상 속도로 재생되도록 초깃값을 둔다.
	InitFinisherAttackSpeed(1.f);
	InitDodgeCooldownRate(1.f);
	InitMarkDetectRadius(0.f);
}

void UStatAttrSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);
	if (Attribute == GetShieldAttribute())
	{
		PeakShield = OldValue > 0.f && NewValue > 0.f ? FMath::Max(PeakShield, NewValue) : NewValue;
		UpdateShieldedTag(NewValue);
	}
}

void UStatAttrSet::UpdateShieldedTag(float NewShield)
{
	if (UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
	{
		ASC->SetLooseGameplayTagCount(RATags::State_Shielded, NewShield > 0.f ? 1 : 0);
	}
}

void UStatAttrSet::SendStatEvent(const FGameplayTag& EventTag, float Magnitude, AActor* InstigatorActor,
	const FGameplayTagContainer& InstigatorTags) const
{
	if (AActor* Owner = GetOwningActor())
	{
		FGameplayEventData Payload;
		Payload.EventTag = EventTag;
		Payload.Target = Owner;
		Payload.Instigator = InstigatorActor;
		Payload.EventMagnitude = Magnitude;
		Payload.InstigatorTags = InstigatorTags;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Owner, EventTag, Payload);
	}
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
		|| Attribute == GetMoveSpeedAttribute()
		|| Attribute == GetFinisherAttackSpeedAttribute()
		|| Attribute == GetMarkDetectRadiusAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetDodgeCooldownRateAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.05f);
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

		const float ShieldBeforeDamage = GetShield();
		const float ShieldPeakBeforeDamage = FMath::Max(PeakShield, ShieldBeforeDamage);
		const float Absorbed = FMath::Min(ShieldBeforeDamage, IncomingDamage);
		if (Absorbed > 0.f)
		{
			SetShield(ShieldBeforeDamage - Absorbed);
		}
		const bool bShieldBroken = ShieldBeforeDamage > 0.f && GetShield() <= 0.f;

		const float Remaining = IncomingDamage - Absorbed;
		if (Remaining > 0.f)
		{
			SetHealth(FMath::Clamp(GetHealth() - Remaining, 0.f, GetMaxHealth()));
		}
		AActor* InstigatorActor = Data.EffectSpec.GetContext().GetInstigator();
		FGameplayTagContainer DamageEffectTags;
		Data.EffectSpec.GetAllAssetTags(DamageEffectTags);
		DamagePushScale = Data.EffectSpec.GetSetByCallerMagnitude(RATags::SetByCaller_PushScale, false, 1.f);
		SendStatEvent(RATags::Event_Stat_Damaged, IncomingDamage, InstigatorActor, DamageEffectTags);
		DamagePushScale = 1.f;
		if (bShieldBroken)
		{
			// PostAttributeChange에서 초기화되기 전의 최고치를 보낸다.
			SendStatEvent(RATags::Event_Stat_ShieldBroken, ShieldPeakBeforeDamage, InstigatorActor);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealingAttribute())
	{
		const float IncomingHealing = GetHealing();
		SetHealing(0.f);
		if (IncomingHealing > 0.f)
		{
			const float UnclampedHealth = GetHealth() + IncomingHealing;
			const float Overheal = UnclampedHealth - GetMaxHealth();
			SetHealth(FMath::Min(UnclampedHealth, GetMaxHealth()));
			if (Overheal > 0.f)
			{
				SendStatEvent(RATags::Event_Stat_Overheal, Overheal, Data.EffectSpec.GetContext().GetInstigator());
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
	{
		PeakShield = GetShield() > 0.f ? FMath::Max(PeakShield, GetShield()) : 0.f;
		UpdateShieldedTag(GetShield());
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
