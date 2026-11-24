#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "ScalableFloat.h"
#include "RuneDefinitionDA.generated.h"

class UGameplayEffect;
class UTexture2D;

/** 룬 효과를 적용할 대상 */
UENUM(BlueprintType)
enum class ERuneEffectTarget : uint8
{
	/** 룬을 가진 캐릭터 자신 (방어막, 회복 등) */
	Self,
	/** 훅 이벤트의 대상 (Payload.Target: 맞은 적, 금 간 벽 등). 대상이 없거나 ASC가 없으면 건너뛴다. */
	HookTarget
};

/** SetByCaller로 GE에 넘기는 수치 하나 */
USTRUCT(BlueprintType)
struct RA_API FRuneSetByCaller
{
	GENERATED_BODY()

	/** GE가 읽는 SetByCaller 태그 (예: SetByCaller.DamageMultiplier) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (Categories = "SetByCaller"))
	FGameplayTag Tag;

	/**
	 * 수치. 레벨 = 중첩 수(1~3)로 읽는다. 상수만 쓰면 모든 중첩이 같은 값이고,
	 * CurveTable 행을 지정하면 중첩별로 다른 값을 쓴다. (README 5장 1/2/3중첩 수치)
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FScalableFloat Value;
};

/**
 * 룬의 최초 발동 하나: 어느 훅에서, 몇 중첩부터, 누구에게, 어떤 GE를, 어떤 수치로.
 * 후속 처리(장판, 연쇄, 방어막 파괴 등)는 GE와 그 GE가 만든 효과 자신의 이벤트로 한다. (AGENTS.md 3장)
 */
USTRUCT(BlueprintType)
struct RA_API FRuneHookEffect
{
	GENERATED_BODY()

	/** 최초 발동 훅. Event.Rune.BasicHit / ComboFinisherHit / RoomEnter / EnemyKill 중 하나 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (Categories = "Event.Rune"))
	FGameplayTag HookEvent;

	/** 이 중첩 수 이상일 때만 발동 (1~3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (ClampMin = "1"))
	int32 MinStack = 1;

	/** 이 중첩 수 이하일 때만 발동. 0이면 제한 없음. (예: 1중첩 효과를 3중첩에서 다른 효과로 바꿀 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (ClampMin = "0"))
	int32 MaxStack = 0;

	/** 적용할 GE. 레벨 = 중첩 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	TSubclassOf<UGameplayEffect> Effect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	ERuneEffectTarget Target = ERuneEffectTarget::HookTarget;

	/** 대상이 가진 태그 조건. 맞지 않으면 건너뛴다. (예: 적에게만, 벽 제외) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FGameplayTagRequirements TargetTagRequirements;

	/** GE에 넘길 SetByCaller 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	TArray<FRuneSetByCaller> SetByCallerValues;

	/**
	 * true면 SetByCaller 수치에 훅의 EventMagnitude를 곱한다(0 이하면 곱하지 않는다).
	 * 공격 훅(BasicHit·ComboFinisherHit)의 EventMagnitude는 그 타의 피해 배율이다.
	 * 예: 파쇄 "3타 추가 피해 +60%" = DamageMultiplier 0.6 × 3타 배율
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	bool bScaleByEventMagnitude = false;

	/** GE 스펙에 붙일 동적 에셋 태그. 받는 쪽이 이 태그로 후속 처리를 고른다. (예: Effect.CrackedWall.Break) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FGameplayTagContainer DynamicAssetTags;
};

/** 중첩 단계 하나 (1중첩 = 인덱스 0) */
USTRUCT(BlueprintType)
struct RA_API FRuneStackLevel
{
	GENERATED_BODY()

	/** 소켓 UI·3지선다에 보여 줄 설명 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FText Description;

	/** 이 중첩일 때 룬 주인에게 붙는 태그 (예: 경직 저항). 중첩이 바뀌면 다시 계산한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FGameplayTagContainer GrantedTags;
};

/**
 * 룬 정의. 룬마다 에셋 하나 (DA_Rune_Break ...). README 5장·8.1
 * 효과 로직은 URuneCombatComp가 공통으로 처리하고, 룬별 차이는 이 데이터(HookEffects·StackLevels)와 GE 에셋으로만 둔다.
 * 새 룬 = 이 에셋 + GE(+ 필요하면 후속 처리용 GE·EC·액터). 코드에서 룬 이름을 참조하지 않는다.
 */
UCLASS(BlueprintType)
class RA_API URuneDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 중첩 합산 키 (URuneCombatComp의 TMap<FName, int32>). 에셋 이름이다. */
	FName GetRuneId() const { return GetFName(); }

	/** 1~MaxStack 범위의 중첩 단계. 없으면 nullptr */
	const FRuneStackLevel* GetStackLevel(int32 Stack) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 룬 식별 태그 (Rune.*) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (Categories = "Rune"))
	FGameplayTag RuneTag;

	/** 최대 중첩 수. 같은 룬을 더 끼워도 이 값을 넘지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune", meta = (ClampMin = "1"))
	int32 MaxStack = 3;

	/** 중첩 단계별 설명·태그 (인덱스 0 = 1중첩) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	TArray<FRuneStackLevel> StackLevels;

	/** 최초 발동 목록 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune")
	TArray<FRuneHookEffect> HookEffects;
};
