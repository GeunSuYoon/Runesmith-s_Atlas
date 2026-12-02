#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemySummonGA.generated.h"

class AEnemyChar;

/** 소환 후보 하나 (M3-1) */
USTRUCT(BlueprintType)
struct RA_API FEnemySummonEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	TSubclassOf<AEnemyChar> EnemyClass;

	/** 고를 비중 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/**
 * 적을 불러내는 공격 (M3-1, 2026-12-02 사용자 요청: 광산 거대 거미가 체력 절반 이하에서 거미류를 소환).
 * 체력 조건은 기반 클래스의 PatternMaxHealthRatio로 건다(BP에서 0.5).
 *
 * 동작
 * - CanActivateAbility: 기반 조건 + 이 GA가 불러내 아직 살아 있는 적이 MaxAliveSummons 미만(0이면 제한 없음).
 * - StartAttack: GetTimeBeforeAttack 뒤 EndWindup → SpawnSummons → GetTimeAfterAttack 뒤 FinishAttack.
 * - SpawnSummons: SummonCount번(살아 있는 수 제한까지) SummonEntries에서 비중으로 하나 골라 주인 둘레 SummonRadius 원 위의 점에 지연 스폰한다.
 *   주인 → 그 점 사이를 선으로 검사해 폰을 막는 벽·문(WorldStatic·WorldDynamic)에 걸리면 막힌 지점에서 WallPullback만큼 당긴 자리를 쓴다
 *   (보스가 벽에 붙어 있어도 벽 너머 다른 칸에 나오지 않게, 2026-12-02 사용자 보고). 그 뒤 가까운 내비메시에 투영한다.
 *   bSummonsDieWithOwner면 주인의 AddLinkedMinion으로 묶어 주인이 죽을 때 함께 죽게 한다. bSummonsDropLoot가 꺼져 있으면 SetDropsEnabled(false)(부산물 파밍 방지).
 *   소환된 적은 BeginPlay에서 스스로 UEnemyEncounterSubsys에 등록되므로 같은 칸의 전투 잠금은 소환된 적까지 모두 죽어야 풀린다.
 * - 경로 표시는 쓰지 않는다(GetTelegraphShape = false). 연출은 BP OnSummoned.
 */
UCLASS(Abstract, Blueprintable)
class RA_API UEnemySummonGA : public UEnemyAttackGA
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual void StartAttack() override;

	void SpawnSummons();

	/** 살아 있는 소환 적 수 (무효 참조는 세지 않는다) */
	int32 GetAliveSummonCount() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Attack|Summon")
	void OnSummoned(AEnemyChar* Summoned);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon")
	TArray<FEnemySummonEntry> SummonEntries;

	/** 한 번에 불러내는 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon", meta = (ClampMin = "1"))
	int32 SummonCount = 2;

	/** 이 GA가 불러낸 적이 동시에 살아 있을 수 있는 수. 0이면 제한 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon", meta = (ClampMin = "0"))
	int32 MaxAliveSummons = 3;

	/** 주인에게서 떨어진 거리(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon", meta = (ClampMin = "0"))
	float SummonRadius = 300.f;

	/** 소환된 적이 부산물을 떨어뜨리는지 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon")
	bool bSummonsDropLoot = false;

	/** 켜면 주인이 죽을 때 소환된 적도 함께 죽는다 (AEnemyChar::AddLinkedMinion, 2026-12-02 사용자 결정) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon")
	bool bSummonsDieWithOwner = true;

	/** 벽에 막힐 때 막힌 지점에서 이만큼(cm) 주인 쪽으로 당겨 놓는다(소환된 적 캡슐이 벽에 묻히지 않게) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Attack|Summon", meta = (ClampMin = "0"))
	float WallPullback = 80.f;

private:
	mutable TArray<TWeakObjectPtr<AEnemyChar>> SummonedEnemies;
};
