#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "RuneCombatComp.generated.h"

class UAbilitySystemComponent;
class URuneDefinitionDA;
struct FGameplayEventData;
struct FRuneHookEffect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRuneStacksChangedSignature);

/**
 * 룬 스택과 최초 발동 처리 (README 5장·8.1). 플레이어 캐릭터에 붙는다.
 *
 * 스택: BaseRunes(영구, 장착 무기 소켓) + RunTempRunes(이번 출정의 임시 룬)를 합쳐 룬마다 개수를 센다.
 *       중첩 수 = min(개수, 룬의 MaxStack). 결과는 TMap<FName(룬 ID), int32>.
 * 발동: 주인 ASC가 받는 4개 훅 GameplayEvent(HookEventTags)를 듣고, 중첩이 있는 룬마다 HandleRuneHook을 부른다.
 *       기본 구현은 룬 데이터의 HookEffects 중 훅·중첩 조건이 맞는 것의 GE를 레벨 = 중첩 수로 적용한다.
 *
 * 훅 Payload 약속 (보내는 쪽이 지킨다)
 * - Instigator = 룬 주인, Target = 훅 대상(맞은 액터, 방 진입은 주인 자신, 처치는 죽은 적)
 * - EventMagnitude = 공격 훅에서 그 타의 피해 배율 (UComboAttackGA)
 *
 * 확장 (M2-1): 새 룬은 데이터(URuneDefinitionDA + GE)만 추가한다. 데이터로 표현할 수 없는 발동 규칙이 생기면
 * 파생 컴포넌트로 HandleRuneHook을 덮기보다 먼저 FRuneHookEffect에 필드를 더하는 쪽을 검토한다.
 */
UCLASS(ClassGroup = (RA), meta = (BlueprintSpawnableComponent))
class RA_API URuneCombatComp : public UActorComponent
{
	GENERATED_BODY()

public:
	URuneCombatComp();

	/** 영구 룬을 바꾼다 (대장간 장착, 무기 교체). 스택을 다시 계산한다. */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	void SetBaseRunes(const TArray<URuneDefinitionDA*>& NewBaseRunes);

	/** 임시 룬을 하나 더한다 (3지선다, M2-1). 소켓 수 제한은 호출하는 쪽이 확인한다. */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	void AddRunTempRune(URuneDefinitionDA* Rune);

	/** 임시 룬을 모두 지운다 (귀환·사망 정산) */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	void ClearRunTempRunes();

	/** 룬 ID(에셋 이름)의 현재 중첩 수. 없으면 0 */
	UFUNCTION(BlueprintPure, Category = "Rune")
	int32 GetStackCount(FName RuneId) const;

	/** 룬 ID → 중첩 수 (1~MaxStack) */
	const TMap<FName, int32>& GetRuneStacks() const { return RuneStacks; }

	UFUNCTION(BlueprintPure, Category = "Rune")
	TArray<URuneDefinitionDA*> GetBaseRunes() const;

	UFUNCTION(BlueprintPure, Category = "Rune")
	TArray<URuneDefinitionDA*> GetRunTempRunes() const;

	UPROPERTY(BlueprintAssignable, Category = "Rune")
	FRuneStacksChangedSignature OnRuneStacksChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * 중첩이 있는 룬 하나에 훅이 왔을 때. 기본 구현은 룬의 HookEffects 중 조건이 맞는 것마다 ApplyHookEffect를 부른다.
	 * @param Stack 1~MaxStack
	 */
	virtual void HandleRuneHook(const URuneDefinitionDA& Rune, int32 Stack, const FGameplayTag& HookTag, const FGameplayEventData& Payload);

	/** HookEffect 하나를 적용한다. 대상 ASC가 없거나 태그 조건이 맞지 않으면 false */
	bool ApplyHookEffect(const URuneDefinitionDA& Rune, int32 Stack, const FRuneHookEffect& HookEffect, const FGameplayEventData& Payload);

	/** 영구 룬 (장착 무기 소켓). 무기 인스턴스(M2-2)가 생기기 전에는 캐릭터 블루프린트 기본값으로 넣는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune")
	TArray<TObjectPtr<URuneDefinitionDA>> BaseRunes;

	/** 이번 출정의 임시 룬. 귀환하면 비운다. */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Rune")
	TArray<TObjectPtr<URuneDefinitionDA>> RunTempRunes;

	/** 듣는 최초 발동 훅. 기본값은 README 8.1의 4개 */
	UPROPERTY(EditDefaultsOnly, Category = "Rune", meta = (Categories = "Event.Rune"))
	FGameplayTagContainer HookEventTags;

	/** 룬 스택 변화와 발동을 LogRune에 남긴다 */
	UPROPERTY(EditDefaultsOnly, Category = "Rune|Debug")
	bool bLogActivation = true;

private:
	void RebuildStacks();
	void OnHookEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload);
	UAbilitySystemComponent* GetOwnerASC() const;

	/** 룬 ID → 중첩 수 */
	TMap<FName, int32> RuneStacks;

	/** 룬 ID → 정의 */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<URuneDefinitionDA>> RuneDefinitions;

	/** 지금 주인에게 붙여 둔 중첩 태그 (StackLevels[].GrantedTags) */
	FGameplayTagContainer AppliedGrantedTags;

	FDelegateHandle HookDelegateHandle;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
};
