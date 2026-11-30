#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayAbilitySpecHandle.h"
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
 * 중첩 단계 (M2-1, RebuildStacks): 룬마다 현재 중첩의 FRuneStackLevel을 주인에게 건다.
 * - GrantedTags: 루스 태그
 * - GrantedEffects: 지속형 GE를 레벨 = 중첩으로 적용하고 핸들을 기억한다(소스 오브젝트 = 룬 정의)
 * - GrantedAbilities: 어빌리티를 레벨 = 중첩, SourceObject = 룬 정의로 부여하고 핸들을 기억한다
 * 스택이 바뀌면 중첩 수가 바뀐 룬만 이전에 건 GE를 제거하고 어빌리티를 ClearAbility한 뒤 새 단계 것을 건다.
 * 중첩이 그대로인 룬의 부여분은 유지한다.
 * EndPlay에서도 모두 떼어 낸다.
 *
 * HookEffect 적용 순서 (ApplyHookEffect)
 * 1. SourceTagRequirements를 주인 ASC 태그로 확인한다.
 * 2. TargetTagRequirements를 훅 대상(Payload.Target)의 ASC 태그로 확인한다(조건이 있는데 ASC가 없으면 건너뛴다).
 *    GE 대상 ASC는 Target에 따라 주인 / 훅 대상이다. Target = HookTarget인데 대상에 ASC가 없으면 GE는 건너뛰되,
 *    SpawnAt = Owner인 액터는 놓는다.
 * 3. Effect가 있으면 GE 스펙(레벨 = 중첩, SetByCaller × 배율, 동적 태그)을 대상에 적용한다.
 * 4. SpawnEffectActor가 있으면 FRuneEffectContext를 채워 ARuneEffectAct::SpawnRuneEffect로 놓는다.
 *    SetByCaller 수치(배율 곱한 값)는 Context.SetByCallerMagnitudes로 넘긴다.
 *
 * 확장: 새 룬은 데이터(URuneDefinitionDA + GE + 효과 액터·후속 GA 블루프린트)만 추가한다. 데이터로 표현할 수 없는 발동 규칙이 생기면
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

	/** 임시 룬을 하나 더한다 (3지선다, M2-1). 임시 소켓이 다 찼으면(HasFreeTempSocket이 false) 더하지 않고 false */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	bool AddRunTempRune(URuneDefinitionDA* Rune);

	/** 임시 룬 Index를 새 룬으로 바꾼다 (소켓이 다 찼을 때 교체, M2-2). Index가 없으면 false */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	bool ReplaceRunTempRune(int32 Index, URuneDefinitionDA* Rune);

	/**
	 * 임시 룬 소켓 수 (M2-2 = 무기 등급 MaxSockets - 낀 영구 룬 수, UEquipmentComp가 정한다). 음수면 제한 없음(기본, 무기 인스턴스가 없는 테스트).
	 * 줄어서 임시 룬이 넘치면 뒤(최근)부터 뺀다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Rune")
	void SetTempRuneCapacity(int32 Capacity);

	UFUNCTION(BlueprintPure, Category = "Rune")
	int32 GetTempRuneCapacity() const { return TempRuneCapacity; }

	UFUNCTION(BlueprintPure, Category = "Rune")
	bool HasFreeTempSocket() const { return TempRuneCapacity < 0 || RunTempRunes.Num() < TempRuneCapacity; }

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

	/** 임시 룬 소켓 수. 음수 = 제한 없음 */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Rune")
	int32 TempRuneCapacity = -1;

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

	/** 룬 하나에 지금 걸어 둔 중첩 단계 부여분 */
	struct FRuneStackGrant
	{
		/** 부여할 때의 중첩 수 */
		int32 Stack = 0;

		/** 중첩 GE (StackLevels[].GrantedEffects) */
		TArray<FActiveGameplayEffectHandle> Effects;

		/** 중첩 어빌리티 (StackLevels[].GrantedAbilities) */
		TArray<FGameplayAbilitySpecHandle> Abilities;
	};

	/** 룬 ID → 지금 걸어 둔 부여분 */
	TMap<FName, FRuneStackGrant> StackGrants;

	/**
	 * 중첩 수가 바뀌었거나 사라진 룬의 부여분만 떼고, 현재 RuneStacks 단계의 것을 건다. RebuildStacks가 부른다.
	 * 중첩이 그대로인 룬의 GE·어빌리티는 건드리지 않는다(후속 GA의 발동 횟수·대기 타이머가 다른 룬의 변화로 초기화되지 않게).
	 */
	void RefreshStackGrants(UAbilitySystemComponent* ASC);

	/** 걸어 둔 중첩 GE·어빌리티를 모두 뗀다. */
	void RemoveStackGrants(UAbilitySystemComponent* ASC);

	/** 룬 하나의 부여분을 뗀다. */
	static void RemoveRuneGrant(UAbilitySystemComponent* ASC, FRuneStackGrant& Grant);

	FDelegateHandle HookDelegateHandle;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
};
