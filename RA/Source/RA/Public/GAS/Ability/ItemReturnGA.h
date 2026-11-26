#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/ItemUseGA.h"
#include "ItemReturnGA.generated.h"

/**
 * 긴급 귀환 부적 (M2-5, README 4.3: 즉시 거점으로 안전 귀환, 지도·배낭 전리품·장착 장비 100% 보존). 본문 T020.
 * - CanActivateAbility: Super + 던전이 있는 월드(UDungeonSubsys에 지어진 던전이 있음)일 때만. 아니면 false라 소모되지 않는다.
 * - UseItem: UExpeditionSubsys::FinishExpedition(폰, true). 1층 입구 귀환과 같은 처리라 보존 규칙이 같다.
 *   UInventoryComp가 활성화 전에 부적 1개를 이미 뺐으므로 귀환 스냅샷에는 남은 부적이 들어간다.
 */
UCLASS(Abstract)
class RA_API UItemReturnGA : public UItemUseGA
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

protected:
	virtual void UseItem() override;
};
