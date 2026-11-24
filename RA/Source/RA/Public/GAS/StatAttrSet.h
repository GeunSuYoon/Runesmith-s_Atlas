#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "StatAttrSet.generated.h"

/**
 * 플레이어와 적이 공용으로 쓰는 기본 능력치.
 * 초깃값은 ACombatChar::InitStatsTable(DataTable)로 넣는다.
 */
UCLASS()
class RA_API UStatAttrSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UStatAttrSet();

	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, Health);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, MaxHealth);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, Shield);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, AttackPower);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, DamageReduction);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, MoveSpeed);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, Damage);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** 현재 체력 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData Health;

	/** 최대 체력 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData MaxHealth;

	/** 방어막. 피해를 체력보다 먼저 흡수한다. */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData Shield;

	/** 공격력 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData AttackPower;

	/** 받는 피해 감소 비율 (0~1). 피해 계산(EC)에서 사용한다. */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData DamageReduction;

	/** 이동 속도. 캐릭터 이동 컴포넌트의 MaxWalkSpeed와 동기화된다. */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData MoveSpeed;

	/** 메타 속성. 최종 피해량을 받아 방어막 → 체력 순서로 깎은 뒤 0으로 돌아간다. */
	UPROPERTY(BlueprintReadOnly, Category = "Stat|Meta")
	FGameplayAttributeData Damage;
};
