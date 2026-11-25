#pragma once

#include "CoreMinimal.h"
#include "Rune/RuneEffectAct.h"
#include "RuneFieldAct.generated.h"

/**
 * 일정 시간 남는 장판 (M2-1). 예: 불꽃 1중첩 작은 불길 장판(2중첩 크기·지속시간 +50%).
 *
 * 동작 계약
 * 1. BeginPlay에서 OnRuneEffectStarted 뒤 반경 Radius(레벨 = 중첩), 지속 EffectLifeSpan(레벨 = 중첩)으로 시작한다.
 *    OnFieldSized(Radius)를 불러 BP가 장판 크기(나이아가라·데칼)를 맞추게 한다.
 * 2. PulseInterval(초)마다 반경 안의 Pawn·WorldDynamic 중 IsValidEffectTarget을 통과한 대상에게 Effect를 적용한다(타이머).
 *    같은 대상이 같은 주기 안에 두 번 받지 않는다.
 * 3. 지속시간이 끝나면 사라진다. 장판 수 제한은 MaxInstancesPerSource(기반 클래스)로 한다.
 */
UCLASS(abstract, Blueprintable)
class RA_API ARuneFieldAct : public ARuneEffectAct
{
	GENERATED_BODY()

public:
	ARuneFieldAct();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 주기마다 범위 안 대상에게 효과를 적용한다. */
	void PulseField();

	/** 장판 크기가 정해졌을 때 (BP 연출 크기 맞추기) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnFieldSized(float FieldRadius);

	/** 주기마다 적용할 GE (화상 GE 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Field")
	TSubclassOf<UGameplayEffect> Effect;

	/** 반경 (cm). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Field")
	FScalableFloat Radius;

	/** 효과 적용 주기 (초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Field", meta = (ClampMin = "0.05"))
	float PulseInterval = 0.5f;

	/** 지금 반경 (BeginPlay에서 정한다) */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rune Effect|Field")
	float CurrentRadius = 0.f;

	FTimerHandle PulseTimerHandle;
};
