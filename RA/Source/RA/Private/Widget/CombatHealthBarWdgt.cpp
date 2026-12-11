#include "Widget/CombatHealthBarWdgt.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Enemy/EnemyChar.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"

void UCombatHealthBarWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (bFollowOwningPawn)
	{
		SetTarget(GetOwningPlayerPawn());
	}
	else
	{
		UpdateBar();
	}
}

void UCombatHealthBarWdgt::NativeDestruct()
{
	Unbind();
	Super::NativeDestruct();
}

void UCombatHealthBarWdgt::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bFollowOwningPawn && GetOwningPlayerPawn() != Target.Get())
	{
		SetTarget(GetOwningPlayerPawn());
	}
	else if (BoundASC.IsValid() && ShownMaxHealth <= 0.f)
	{
		UpdateBar();
	}
}

void UCombatHealthBarWdgt::SetTarget(AActor* InTarget)
{
	Unbind();
	Target = InTarget;
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(InTarget);
	if (ASC)
	{
		BoundASC = ASC;
		HealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute())
			.AddUObject(this, &UCombatHealthBarWdgt::HandleAttributeChanged);
		MaxHealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetMaxHealthAttribute())
			.AddUObject(this, &UCombatHealthBarWdgt::HandleAttributeChanged);
		ShieldHandle = ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetShieldAttribute())
			.AddUObject(this, &UCombatHealthBarWdgt::HandleAttributeChanged);
	}
	if (NameText)
	{
		const AEnemyChar* Enemy = Cast<AEnemyChar>(InTarget);
		const FText Name = Enemy ? Enemy->GetEnemyDisplayName() : FText::GetEmpty();
		NameText->SetText(Name);
		NameText->SetVisibility(Name.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	UpdateBar();
}

void UCombatHealthBarWdgt::Unbind()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute()).Remove(HealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetMaxHealthAttribute()).Remove(MaxHealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetShieldAttribute()).Remove(ShieldHandle);
	}
	BoundASC.Reset();
	Target.Reset();
	HealthHandle.Reset();
	MaxHealthHandle.Reset();
	ShieldHandle.Reset();
}

void UCombatHealthBarWdgt::UpdateBar()
{
	const UAbilitySystemComponent* ASC = BoundASC.Get();
	const float Health = ASC ? ASC->GetNumericAttribute(UStatAttrSet::GetHealthAttribute()) : 0.f;
	const float MaxHealth = ASC ? ASC->GetNumericAttribute(UStatAttrSet::GetMaxHealthAttribute()) : 0.f;
	const float Shield = ASC ? ASC->GetNumericAttribute(UStatAttrSet::GetShieldAttribute()) : 0.f;
	ShownMaxHealth = MaxHealth;

	if (bHideWhenDead)
	{
		const bool bDead = !ASC || Health <= 0.f || ASC->HasMatchingGameplayTag(RATags::State_Dead);
		SetVisibility(bDead ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (HealthBar)
	{
		HealthBar->SetPercent(MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f);
	}
	if (ShieldBar)
	{
		ShieldBar->SetPercent(MaxHealth > 0.f ? FMath::Clamp(Shield / MaxHealth, 0.f, 1.f) : 0.f);
		ShieldBar->SetVisibility(Shield > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (HealthText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Health"), FText::AsNumber(FMath::CeilToInt(Health)));
		Args.Add(TEXT("MaxHealth"), FText::AsNumber(FMath::CeilToInt(MaxHealth)));
		Args.Add(TEXT("Shield"), FText::AsNumber(FMath::CeilToInt(Shield)));
		HealthText->SetText(FText::Format(HealthFormat, Args));
	}
}

void UCombatHealthBarWdgt::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateBar();
}
