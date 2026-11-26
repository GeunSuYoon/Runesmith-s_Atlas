#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnemyTelegraphSubsys.generated.h"

class AEnemyTelegraphAct;

/**
 * 적 공격 경로 표시 생성·제거 (2026-11-26 사용자 결정).
 * 표시는 적에게 붙이지 않고 월드의 고정 위치에 스폰한다. 표시가 나온 뒤 적이 밀리거나 움직여도 범위는 그 자리에 남는다.
 *
 * 동작 계약
 * - ShowTelegraph: Class가 비었거나 Length ≤ 0이면 nullptr. 아니면 Origin(바닥 높이)에 Direction(수평) 방향으로 스폰하고
 *   SetShape(Start, Length, Width, Duration)를 부른 뒤 반환한다. Owner는 스폰 Owner(정리·디버그용)로만 쓴다.
 * - HideTelegraph: 유효하면 지운다. 이미 지워졌으면 아무것도 하지 않는다.
 * - Deinitialize: 이 서브시스템이 스폰해 아직 남아 있는 표시를 모두 지운다.
 */
UCLASS()
class RA_API UEnemyTelegraphSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	AEnemyTelegraphAct* ShowTelegraph(TSubclassOf<AEnemyTelegraphAct> Class, AActor* Owner, const FVector& Origin,
		const FVector& Direction, float Start, float Length, float Width, float Duration);

	void HideTelegraph(AEnemyTelegraphAct* Telegraph);

private:
	TArray<TWeakObjectPtr<AEnemyTelegraphAct>> ActiveTelegraphs;
};
