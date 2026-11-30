#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GAS/Ability/ItemUseGA.h"
#include "ItemEffectGA.generated.h"

class UGameplayEffect;

/**
 * 자신에게 GE를 거는 소비템 (회복 물약 등, M2-5). 본문 T020.
 * UseItem: SelfEffects 각각을 레벨 = 어빌리티 레벨로 만들고 SetByCallerMagnitudes를 모두 넣어 자신에게 건다.
 * 회복 물약 = GE_Item_HealPotion(Instant, Healing = MaxHealth(Target) × CT_Item_Stat 'HealPotion.HealRatio', 원본 Data/Item/Stat.csv).
 * GE의 AttributeBased 계수는 SetByCaller를 받을 수 없어 비율은 커브 테이블에 둔다(룬 회복 GE와 같은 방식). SetByCallerMagnitudes는 다른 GE용.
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
