#include "Character/TrainingDummyChar.h"

#include "AbilitySystemComponent.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "TimerManager.h"

void ATrainingDummyChar::BeginPlay()
{
	Super::BeginPlay();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		DamagedHandle = ASC->GenericGameplayEventCallbacks.FindOrAdd(RATags::Event_Stat_Damaged)
			.AddUObject(this, &ATrainingDummyChar::OnDamaged);
	}
}

void ATrainingDummyChar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RegenTimer);
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (auto* Callbacks = ASC->GenericGameplayEventCallbacks.Find(RATags::Event_Stat_Damaged))
		{
			Callbacks->Remove(DamagedHandle);
		}
	}
	DamagedHandle.Reset();
	Super::EndPlay(EndPlayReason);
}

void ATrainingDummyChar::OnDamaged(const FGameplayEventData* Payload)
{
	if (IsDead())
	{
		return;
	}
	if (RegenDelay <= 0.f)
	{
		Regenerate();
		return;
	}
	GetWorldTimerManager().SetTimer(RegenTimer, this, &ATrainingDummyChar::Regenerate, RegenDelay, false);
}

void ATrainingDummyChar::Regenerate()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	const UStatAttrSet* Stats = GetStatAttrSet();
	if (IsDead() || !ASC || !Stats)
	{
		return;
	}
	const float MaxHealth = Stats->GetMaxHealth();
	const float NewHealth = FMath::Min(MaxHealth, Stats->GetHealth() + MaxHealth * RegenRatio);
	ASC->SetNumericAttributeBase(UStatAttrSet::GetHealthAttribute(), NewHealth);
}
