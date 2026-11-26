#include "Character/CombatChar.h"

#include "AbilitySystemComponent.h"
#include "Component/HitReactComp.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"

ACombatChar::ACombatChar()
{
	AbilitySystemComp = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComp"));

	// 기본 서브오브젝트로 만든 AttributeSet은 같은 액터의 ASC에 자동 등록된다.
	StatAttrSet = CreateDefaultSubobject<UStatAttrSet>(TEXT("StatAttrSet"));

	// 기본 설정은 모두 0이라 BP에서 수치를 넣기 전에는 반응하지 않는다.
	HitReactComp = CreateDefaultSubobject<UHitReactComp>(TEXT("HitReactComp"));
}

UAbilitySystemComponent* ACombatChar::GetAbilitySystemComponent() const
{
	return AbilitySystemComp;
}

bool ACombatChar::IsDead() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(RATags::State_Dead);
}

void ACombatChar::BeginPlay()
{
	// 룬 컴포넌트의 BeginPlay가 스탯 초기화 이후에 중첩 GE를 적용하도록 한다.
	InitializeAbilitySystem();

	Super::BeginPlay();
}

void ACombatChar::InitializeAbilitySystem()
{
	check(AbilitySystemComp);

	AbilitySystemComp->InitAbilityActorInfo(this, this);
	AbilitySystemComp->AddLooseGameplayTags(DefaultOwnedTags);

	if (InitStatsTable)
	{
		const float OldShield = StatAttrSet->GetShield();
		AbilitySystemComp->InitStats(UStatAttrSet::StaticClass(), InitStatsTable);
		// InitStats는 테이블 값을 직접 써서 속성 변경 콜백을 거치지 않는다.
		StatAttrSet->PostAttributeChange(UStatAttrSet::GetShieldAttribute(), OldShield, StatAttrSet->GetShield());
	}

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (AbilityClass)
		{
			AbilitySystemComp->GiveAbility(FGameplayAbilitySpec(AbilityClass));
		}
	}

	FGameplayEffectContextHandle Context = AbilitySystemComp->MakeEffectContext();
	Context.AddSourceObject(this);
	for (const TSubclassOf<UGameplayEffect>& EffectClass : StartupEffects)
	{
		if (EffectClass)
		{
			const FGameplayEffectSpecHandle Spec = AbilitySystemComp->MakeOutgoingSpec(EffectClass, 1.f, Context);
			if (Spec.IsValid())
			{
				AbilitySystemComp->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			}
		}
	}

	AbilitySystemComp->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute())
		.AddUObject(this, &ACombatChar::OnHealthChanged);
	AbilitySystemComp->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetMoveSpeedAttribute())
		.AddUObject(this, &ACombatChar::OnMoveSpeedChanged);

	// 초기 이동 속도를 이동 컴포넌트에 반영한다. 테이블에 값이 없으면(0) 컴포넌트 기본값을 유지한다.
	if (StatAttrSet->GetMoveSpeed() > 0.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = StatAttrSet->GetMoveSpeed();
	}
}

void ACombatChar::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	// T014: 체력이 줄었고 Data.GEModData가 있으면 LastDamageInstigator 갱신 (헤더의 GetLastDamageInstigator 계약)

	if (Data.NewValue <= 0.f && !IsDead())
	{
		AbilitySystemComp->AddLooseGameplayTag(RATags::State_Dead);
		HandleDeath();
	}
}

void ACombatChar::OnMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	GetCharacterMovement()->MaxWalkSpeed = Data.NewValue;
}

void ACombatChar::HandleDeath()
{
}
