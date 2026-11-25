#pragma once

#include "CoreMinimal.h"
#include "Rune/RuneEffectAct.h"
#include "RuneChainAct.generated.h"

/**
 * 대상에서 주변 대상으로 이어지는 연쇄 효과 (M2-1). 예: 벼락 3중첩 "기절 발동 시 주변 적 2명에게 연쇄 번개".
 *
 * 동작 계약
 * 1. BeginPlay: 시작점 = Context.TargetActor(없으면 액터 위치). 시작 대상은 AffectedActors에 넣어 다시 고르지 않는다.
 * 2. 최대 MaxTargets(레벨 = 중첩)명까지 고른다. bHopFromLastTarget이 false면 모두 시작점 기준 반경 Radius 안에서 가까운 순서,
 *    true면 마지막으로 맞은 대상 기준으로 한 명씩 다음 대상을 찾는다(사슬 모양).
 *    후보는 Pawn 중 IsValidEffectTarget을 통과하고 AffectedActors에 없는 액터다.
 * 3. 고른 대상마다 Effect를 적용하고 OnChainLink(이전 위치 액터, 대상)를 부른 뒤 AffectedActors에 넣는다. 링크 사이에 LinkInterval(초) 간격을 둘 수 있다.
 * 4. 다 고르면 DestroyDelay 뒤 사라진다. 연쇄는 이 액터 하나 안에서 끝나며 새 효과 액터를 놓지 않는다.
 */
UCLASS(abstract, Blueprintable)
class RA_API ARuneChainAct : public ARuneEffectAct
{
	GENERATED_BODY()

public:
	ARuneChainAct();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 다음 대상 하나에 이어서 효과를 적용한다. 더 없으면 끝낸다. */
	void ChainNext();

	/** 링크 하나가 이어졌을 때 (BP 연출: 번개 빔) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnChainLink(AActor* FromActor, AActor* ToActor);

	/** 대상에게 적용할 GE (피해, 기절 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain")
	TSubclassOf<UGameplayEffect> Effect;

	/** 대상 찾는 반경 (cm). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain")
	FScalableFloat Radius;

	/** 연쇄 대상 수. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain")
	FScalableFloat MaxTargets;

	/** true면 마지막 대상에서 다음 대상을 찾는다(사슬), false면 시작점 주변에서 모두 찾는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain")
	bool bHopFromLastTarget = false;

	/** 링크 사이 간격 (초). 0이면 한 프레임에 모두 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain", meta = (ClampMin = "0"))
	float LinkInterval = 0.08f;

	/** 다 이은 뒤 사라지기까지 (초, 연출용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Chain", meta = (ClampMin = "0"))
	float DestroyDelay = 0.5f;

	/** 지금까지 이은 대상 수 */
	int32 LinkedCount = 0;

	/** 이번에 고를 수 있는 대상 수 */
	int32 TargetLimit = 0;

	/** 마지막으로 맞은 액터 (사슬 시작점) */
	TWeakObjectPtr<AActor> LastLinkedActor;

	FTimerHandle LinkTimerHandle;
};
