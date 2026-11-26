#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ItemUseGA.generated.h"

class UItemDefinitionDA;

/**
 * 소비 아이템 사용 어빌리티 기반 (M2-5, README 4.3). 본문 T020.
 * UItemDefinitionDA::UseAbility에 이 계열 BP(GA_Item_<이름>)를 넣는다. UInventoryComp::UseSlot이 SourceObject = 아이템 정의로
 * 부여하고, 1개를 먼저 뺀 뒤 활성화한다(실패하면 되돌린다). 그래서 쓸 수 없는 상황은 CanActivateAbility에서 막는다.
 * 파생: UItemEffectGA(자기 GE: 회복 물약), UItemReturnGA(긴급 귀환 부적), UItemFlareGA(탐지 조명탄).
 *
 * 공통 기본값(생성자): InstancedPerActor, AbilityTags·ActivationOwnedTags = Ability.Item, ActivationBlockedTags = State.Dead.
 * - GetItemDefinition: 현재 스펙의 SourceObject를 UItemDefinitionDA로.
 * - ActivateAbility: CommitAbility 실패면 취소로 끝 → OnItemUsed(BP 연출) → UseItem() → bEndImmediately면 EndAbility.
 */
UCLASS(Abstract)
class RA_API UItemUseGA : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UItemUseGA();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	/** 효과 본체. 파생 클래스가 구현한다 */
	virtual void UseItem() PURE_VIRTUAL(UItemUseGA::UseItem, );

	const UItemDefinitionDA* GetItemDefinition() const;

	/** UseItem 직전 BP 연출(소리·이펙트) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item")
	void OnItemUsed();

	/** true면 UseItem 뒤 바로 끝낸다. 지속 효과를 직접 관리하는 파생 클래스는 false로 두고 스스로 끝낸다 */
	UPROPERTY(EditDefaultsOnly, Category = "Item")
	bool bEndImmediately = true;
};
