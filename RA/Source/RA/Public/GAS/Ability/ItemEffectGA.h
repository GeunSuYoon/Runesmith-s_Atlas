#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GAS/Ability/ItemUseGA.h"
#include "ItemEffectGA.generated.h"

class UGameplayEffect;

/**
 * 자신에게 GE를 거는 소비템 (회복 물약 등, M2-5). 본문 T020.
 * UseItem: SelfEffects 각각을 레벨 = 어빌리티 레벨로 만들고 SetByCallerMagnitudes를 모두 넣어 자신에게 건다.
 * 회복 물약 = GE_Item_HealPotion(Instant, Healing = MaxHealth(Target) × SetByCaller.Magnitude) + SetByCaller.Magnitude 값.
 */
UCLASS(Abstract)
class RA_API UItemEffectGA : public UItemUseGA
{
	GENERATED_BODY()

protected:
	virtual void UseItem() override;

	UPROPERTY(EditDefaultsOnly, Category = "Item")
	TArray<TSubclassOf<UGameplayEffect>> SelfEffects;

	/** 모든 SelfEffects에 넣을 SetByCaller 수치 (예: SetByCaller.Magnitude = 0.35 → 최대 체력 35% 회복) */
	UPROPERTY(EditDefaultsOnly, Category = "Item")
	TMap<FGameplayTag, float> SetByCallerMagnitudes;
};
