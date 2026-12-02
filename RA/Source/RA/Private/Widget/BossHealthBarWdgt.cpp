#include "Widget/BossHealthBarWdgt.h"

#include "AbilitySystemComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "GAS/StatAttrSet.h"
#include "Subsystem/EnemyEncounterSubsys.h"

void UBossHealthBarWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UEnemyEncounterSubsys* Encounter = UWorld::GetSubsystem<UEnemyEncounterSubsys>(GetWorld());
	if (Encounter)
	{
		Encounter->OnBossChanged.AddUniqueDynamic(this, &UBossHealthBarWdgt::HandleBossChanged);
	}
	BindBoss(Encounter ? Encounter->GetActiveBoss() : nullptr);
}

void UBossHealthBarWdgt::NativeDestruct()
{
	if (UEnemyEncounterSubsys* Encounter = UWorld::GetSubsystem<UEnemyEncounterSubsys>(GetWorld()))
	{
		Encounter->OnBossChanged.RemoveDynamic(this, &UBossHealthBarWdgt::HandleBossChanged);
	}
	UnbindBoss();
	Super::NativeDestruct();
}

void UBossHealthBarWdgt::BindBoss(AEnemyChar* Boss)
{
	UAbilitySystemComponent* ASC = IsValid(Boss) ? Boss->GetAbilitySystemComponent() : nullptr;
	if (ASC && BoundBoss.Get() == Boss)
	{
		return;
	}

	UnbindBoss();
	if (!ASC)
	{
		return;
	}

	BoundBoss = Boss;
	HealthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute())
		.AddUObject(this, &UBossHealthBarWdgt::HandleAttributeChanged);
	MaxHealthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetMaxHealthAttribute())
		.AddUObject(this, &UBossHealthBarWdgt::HandleAttributeChanged);

	if (BossNameText)
	{
		BossNameText->SetText(Boss->GetEnemyDisplayName());
	}
	UpdateBar();
	UWidget* Root = BarRoot ? BarRoot.Get() : this;
	Root->SetVisibility(ESlateVisibility::HitTestInvisible);
	OnBossShown();
}

void UBossHealthBarWdgt::UnbindBoss()
{
	const bool bWasBound = HealthChangedHandle.IsValid() || MaxHealthChangedHandle.IsValid();
	if (const AEnemyChar* Boss = BoundBoss.Get())
	{
		if (UAbilitySystemComponent* ASC = Boss->GetAbilitySystemComponent())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute()).Remove(HealthChangedHandle);
			ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetMaxHealthAttribute()).Remove(MaxHealthChangedHandle);
		}
	}
	BoundBoss.Reset();
	HealthChangedHandle.Reset();
	MaxHealthChangedHandle.Reset();

	UWidget* Root = BarRoot ? BarRoot.Get() : this;
	Root->SetVisibility(ESlateVisibility::Collapsed);
	if (bWasBound)
	{
		OnBossHidden();
	}
}

void UBossHealthBarWdgt::UpdateBar()
{
	const AEnemyChar* Boss = BoundBoss.Get();
	const UAbilitySystemComponent* ASC = Boss ? Boss->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return;
	}

	const float Health = ASC->GetNumericAttribute(UStatAttrSet::GetHealthAttribute());
	const float MaxHealth = ASC->GetNumericAttribute(UStatAttrSet::GetMaxHealthAttribute());
	if (HealthBar)
	{
		HealthBar->SetPercent(MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f);
	}
	if (HealthText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Health"), FText::AsNumber(FMath::CeilToInt(Health)));
		Args.Add(TEXT("MaxHealth"), FText::AsNumber(FMath::CeilToInt(MaxHealth)));
		HealthText->SetText(FText::Format(HealthFormat, Args));
	}
}

void UBossHealthBarWdgt::HandleBossChanged(AEnemyChar* Boss, bool bAlive)
{
	if (bAlive)
	{
		BindBoss(Boss);
	}
	else if (BoundBoss.HasSameIndexAndSerialNumber(TWeakObjectPtr<AEnemyChar>(Boss)))
	{
		const UEnemyEncounterSubsys* Encounter = UWorld::GetSubsystem<UEnemyEncounterSubsys>(GetWorld());
		BindBoss(Encounter ? Encounter->GetActiveBoss() : nullptr);
	}
}

void UBossHealthBarWdgt::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateBar();
}
