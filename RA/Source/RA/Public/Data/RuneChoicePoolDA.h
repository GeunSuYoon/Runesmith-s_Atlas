#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RuneChoicePoolDA.generated.h"

class URuneDefinitionDA;

/** 3지선다 후보 하나 */
USTRUCT(BlueprintType)
struct RA_API FRuneChoiceEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	TObjectPtr<URuneDefinitionDA> Rune;

	/** 뽑힐 비중. 0이면 뽑히지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/**
 * 임시 룬 3지선다 후보 풀 (M2-1). 던전 정의(UDungeonDefinitionDA::RuneChoicePool)나 룬 성소가 가리킨다.
 * 에셋 이름: DA_RuneChoicePool_<던전 또는 용도> (예: DA_RuneChoicePool_OldMine)
 */
UCLASS(BlueprintType)
class RA_API URuneChoicePoolDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 후보를 뽑는다 (비복원 가중 추첨, 같은 룬은 한 번만).
	 * - Weight ≤ 0이거나 Rune이 없는 항목은 뺀다.
	 * - bExcludeMaxStacked면 CurrentStacks[룬 ID] ≥ 그 룬의 MaxStack인 룬을 뺀다.
	 * - 같은 룬이 여러 항목에 있으면 비중을 더해 한 후보로 본다.
	 * - 남은 후보가 ChoiceCount보다 적으면 남은 만큼만 돌려준다.
	 * @param CurrentStacks 룬 ID → 현재 중첩 (URuneCombatComp::GetRuneStacks)
	 */
	void DrawChoices(const TMap<FName, int32>& CurrentStacks, FRandomStream& Stream, TArray<URuneDefinitionDA*>& OutChoices) const;

	/** 후보 목록 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	TArray<FRuneChoiceEntry> Entries;

	/** 한 번에 보여 줄 후보 수 (README: 3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice", meta = (ClampMin = "1"))
	int32 ChoiceCount = 3;

	/** true면 이미 최대 중첩인 룬은 후보에서 뺀다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	bool bExcludeMaxStacked = true;

	/** true면 고르지 않고 닫을 수 있다(성소는 다시 쓸 수 있게 남는다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	bool bCanSkip = true;

	/**
	 * true면 건너뛴 3지선다의 후보를 요청한 쪽(Source, 예: 룬 성소)마다 기억했다가, 같은 쪽이 다시 열면 같은 후보를 보여 준다
	 * (건너뛰고 다시 열어 새로 뽑는 것을 막는다). 그사이 최대 중첩이 된 후보는 bExcludeMaxStacked면 빼고, 다 빠지면 새로 뽑는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice", meta = (EditCondition = "bCanSkip"))
	bool bRememberSkippedChoices = true;
};
