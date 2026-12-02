#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "TrainingDummyChar.generated.h"

struct FGameplayEventData;

/**
 * 훈련장 허수아비 (M3-2, 사용자 요청 12-02: 맞을 때마다 약 0.5초 뒤 체력을 회복해 쓰러지지 않게).
 * BP_Town_TrainingDummy의 부모. 능력치·진영(Team.Enemy)·메시는 BP와 InitStatsTable에서 정한다.
 *
 * 동작 계약
 * - BeginPlay: 자기 ASC의 Event.Stat.Damaged(UStatAttrSet이 피해를 받을 때 보냄)를 구독한다.
 * - 피해 이벤트마다 회복 타이머를 RegenDelay로 다시 건다(연타 중에는 기다리고, 마지막 타격 RegenDelay초 뒤 한 번 회복).
 * - 타이머: 살아 있으면 Health = Health + MaxHealth × RegenRatio(최대 MaxHealth), 방어막은 건드리지 않는다.
 * - 한 방에 체력이 0이 되면 평소처럼 쓰러진다(ACombatChar). 수치를 BP에서 크게 두어 막는다.
 */
UCLASS(abstract)
class RA_API ATrainingDummyChar : public ACombatChar
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 마지막 피해 후 회복까지의 시간(초) */
	UPROPERTY(EditDefaultsOnly, Category = "Training Dummy", meta = (ClampMin = "0"))
	float RegenDelay = 0.5f;

	/** 한 번에 회복하는 양 = 최대 체력 × 이 값 (1 = 가득) */
	UPROPERTY(EditDefaultsOnly, Category = "Training Dummy", meta = (ClampMin = "0", ClampMax = "1"))
	float RegenRatio = 1.f;

private:
	void OnDamaged(const FGameplayEventData* Payload);
	void Regenerate();

	FDelegateHandle DamagedHandle;
	FTimerHandle RegenTimer;
};
