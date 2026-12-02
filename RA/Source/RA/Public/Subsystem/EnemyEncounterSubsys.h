#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnemyEncounterSubsys.generated.h"

class AEnemyChar;
class URuneDefinitionDA;

/** 적 무리 하나의 키: 층 + 칸. 던전이 없는 레벨(테스트 레벨)은 층 INDEX_NONE, 칸 (INDEX_NONE, INDEX_NONE) 하나로 묶는다 */
USTRUCT(BlueprintType)
struct RA_API FEnemyEncounterKey
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	int32 FloorIndex = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	FIntPoint Coord = FIntPoint(INDEX_NONE, INDEX_NONE);

	bool operator==(const FEnemyEncounterKey& Other) const { return FloorIndex == Other.FloorIndex && Coord == Other.Coord; }
	friend uint32 GetTypeHash(const FEnemyEncounterKey& Key) { return HashCombine(GetTypeHash(Key.FloorIndex), GetTypeHash(Key.Coord)); }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEncounterCleared, FEnemyEncounterKey, Key, AActor*, Killer);
/** 보스가 나타나거나(bAlive = true, RegisterEnemy) 사라질 때(죽음·층 이동으로 제거) (M3-1) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossChanged, AEnemyChar*, Boss, bool, bAlive);
/** 적이 죽을 때마다 (M3-1, 의뢰 진행 표시 갱신용) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyKilled, AEnemyChar*, Enemy);

/**
 * 칸별 적 무리 추적과 전투 보상 3지선다 (M2-4, 본문 T015).
 *
 * 동작 계약
 * - RegisterEnemy(적): 키 = UDungeonSubsys에 지형이 있으면 (GetCurrentFloor, WorldToCell(적 위치)), 없으면 기본 키.
 *   Alive[키]에 더하고 적 → 키를 기억한다.
 * - UnregisterEnemy(적): 죽지 않고 사라진 적(층 이동). Alive에서 빼기만 하고 정리 판정을 하지 않는다.
 * - NotifyEnemyDied(적, Killer): Alive에서 뺀다. 그 키의 남은 적이 0이면 "칸 정리":
 *   1) OnEncounterCleared(키, Killer) 브로드캐스트.
 *   2) 전투 보상 판정: 이미 판정한 키(RewardRolledKeys, 출정 = 월드 동안 유지)면 건너뛴다. 아니면 기록하고,
 *      던전 정의(UDungeonSubsys::GetDefinition)가 있으면 bCombatRewardRoomsOnly일 때 방(bIsRoom) 칸만,
 *      RewardStream.FRand() < CombatRewardChance면 RequestReward. 던전 정의가 없으면(던전 없는 테스트 레벨) 보상 없음.
 *   RewardStream은 처음 쓸 때 UDungeonSubsys::GetRunSeed()로 초기화한다(README 1장: 보상은 RunSeed).
 * - RequestReward: Chooser = 플레이어 폰(0번). URuneChoiceSubsys::RequestCombatRewardChoice(Chooser, Source = this)가
 *   false이고 URuneChoiceSubsys에 진행 중인 요청이 있으면 PendingRewards++ 하고, OnRuneChoiceResolved 때 하나씩 다시 요청한다
 *   (다른 이유로 실패하면 버린다).
 * - 층을 옮기면 그 층 적은 UnregisterEnemy로 빠지고, 다시 오면 다시 스폰·등록된다(처치 기억은 아직 없음, 제한 참고).
 *   이미 보상을 판정한 칸은 다시 정리해도 보상이 없다.
 */
UCLASS()
class RA_API UEnemyEncounterSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void RegisterEnemy(AEnemyChar* Enemy);

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void UnregisterEnemy(AEnemyChar* Enemy);

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void NotifyEnemyDied(AEnemyChar* Enemy, AActor* Killer);

	/** 그 키에 살아 있는 적 수 */
	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetAliveCount(const FEnemyEncounterKey& Key) const;

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FOnEncounterCleared OnEncounterCleared;

	// ---- 처치 기록·보스 (M3-1) ----
	// - NotifyEnemyDied가 이번 출정(월드)의 처치 수를 적 클래스별로 센다(RunKillCounts). 층을 옮겨도 남는다.
	// - bIsBoss 적이 RegisterEnemy되면 OnBossChanged(적, true), 죽거나 UnregisterEnemy되면 OnBossChanged(적, false).
	//   살아 있는 보스는 GetActiveBoss로 얻는다(여럿이면 마지막에 등록된 것).

	/** 이번 출정에서 EnemyClass(또는 그 자식 클래스) 적을 처치한 수 */
	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetRunKillCount(TSubclassOf<AEnemyChar> EnemyClass) const;

	/** 살아 있는 보스. 없으면 nullptr */
	UFUNCTION(BlueprintPure, Category = "Encounter")
	AEnemyChar* GetActiveBoss() const;

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FOnBossChanged OnBossChanged;

	UPROPERTY(BlueprintAssignable, Category = "Encounter")
	FOnEnemyKilled OnEnemyKilled;

private:
	FEnemyEncounterKey MakeKey(const AEnemyChar* Enemy) const;
	void RollCombatReward(const FEnemyEncounterKey& Key);
	void RequestReward();

	UFUNCTION()
	void OnRuneChoiceResolved(UObject* Source, URuneDefinitionDA* ChosenRune);

	TMap<FEnemyEncounterKey, int32> Alive;
	TMap<TWeakObjectPtr<AEnemyChar>, FEnemyEncounterKey> EnemyKeys;
	TSet<FEnemyEncounterKey> RewardRolledKeys;
	/** 이번 출정 처치 수 (정확한 클래스별) */
	TMap<TWeakObjectPtr<UClass>, int32> RunKillCounts;
	/** 살아 있는 보스 (등록 순서) */
	TArray<TWeakObjectPtr<AEnemyChar>> ActiveBosses;
	FRandomStream RewardStream;
	bool bRewardStreamInitialized = false;
	int32 PendingRewards = 0;
	bool bBoundToRuneChoice = false;
};
