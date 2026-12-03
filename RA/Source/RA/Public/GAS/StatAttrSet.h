#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "StatAttrSet.generated.h"

/**
 * 플레이어와 적이 공용으로 쓰는 기본 능력치.
 * 초깃값은 ACombatChar::InitStatsTable(DataTable)로 넣는다.
 *
 * 능력치 이벤트 (M2-1, PostGameplayEffectExecute에서 자기 액터(GetOwningActor)에 GameplayEvent로 보낸다)
 * - Event.Stat.Damaged: Damage로 최종 피해 > 0이 들어왔을 때. Instigator = GE 스펙 컨텍스트의 Instigator(공격자),
 *   Target = 자기 액터, EventMagnitude = 최종 피해량(방어막 흡수 포함),
 *   InstigatorTags = 피해 GE 스펙의 에셋 태그 전부(Data.EffectSpec.GetAllAssetTags, 동적 태그 포함. M2-4).
 *   UHitReactComp가 Effect.Hit.NoReact(지속 피해)를 거르는 데 쓴다.
 * - Event.Stat.ShieldBroken: 피해로 Shield가 0보다 큰 값에서 0이 되었을 때. EventMagnitude = PeakShield
 *   (마지막으로 0에서 올라간 뒤의 최고치). 보낸 뒤 PeakShield를 0으로 되돌린다.
 * - Event.Stat.Overheal: Healing이 최대 체력을 넘었을 때. EventMagnitude = 넘친 양
 * 루스 태그: Shield > 0인 동안 State.Shielded를 붙이고, 0이 되면 뗀다 (Shield가 바뀌는 모든 경로에서 맞춘다).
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
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, FinisherAttackSpeed);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, Healing);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, DodgeCooldownRate);
	ATTRIBUTE_ACCESSORS_BASIC(UStatAttrSet, MarkDetectRadius);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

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

	/**
	 * 3타(피니시) 재생 속도 배율. 기본 1 (생성자 초깃값, InitStatsTable 행으로 바꿀 수 있다). 0 이하는 1로 본다.
	 * UComboAttackGA가 피니시 타 섹션을 이 배율로 재생한다. (파쇄 2중첩 "3타 발동 속도 +25%" = 지속 GE Additive +0.25)
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData FinisherAttackSpeed;

	/**
	 * 회피 쿨다운 배율 (2026-12-03, 가죽 방어구 회피 쿨감). 기본 1(생성자 초깃값). UDodgeGA가 쿨다운 시간에 곱한다. 0.05 미만은 0.05로 본다.
	 * 가죽 GE가 CT_Armor_Stat Leather.DodgeCooldownRatio로 곱한다.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData DodgeCooldownRate;

	/**
	 * 표식 탐지 반경 (cm, 2026-12-03). 기본 0(생성자) — 플레이어는 InitStatsTable 행 StatAttrSet.MarkDetectRadius로 준다.
	 * UDungeonSubsys가 이 반경 안의 미조사 표식 칸을 지도에 드러내고(RevealCells), 레이더(URadarWdgt)가 그 표식을 보인다. 가죽 GE가 Leather.DetectRadiusRatio로 곱한다.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat")
	FGameplayAttributeData MarkDetectRadius;

	/**
	 * 메타 속성. 회복량을 받아 체력을 최대 체력까지 올린 뒤 0으로 돌아간다.
	 * 최대 체력을 넘친 양은 Event.Stat.Overheal로 알린다. 회복 GE는 Health 대신 이 속성에 더한다.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Stat|Meta")
	FGameplayAttributeData Healing;

	/**
	 * 지금 처리 중인 피해 GE의 SetByCaller.PushScale(없으면 1). Event.Stat.Damaged를 받는 동안(UHitReactComp 밀림)만 의미가 있고,
	 * 이벤트를 보낸 뒤 1로 돌아간다.
	 */
	float GetDamagePushScale() const { return DamagePushScale; }

private:
	float DamagePushScale = 1.f;

	/** 마지막으로 Shield가 0에서 올라간 뒤의 최고치. Event.Stat.ShieldBroken의 EventMagnitude */
	float PeakShield = 0.f;

	/** Shield 값에 맞춰 State.Shielded 루스 태그를 붙이거나 뗀다. */
	void UpdateShieldedTag(float NewShield);

	/** 자기 액터에 능력치 이벤트를 보낸다. */
	void SendStatEvent(const FGameplayTag& EventTag, float Magnitude, AActor* InstigatorActor,
		const FGameplayTagContainer& InstigatorTags = FGameplayTagContainer()) const;
};
