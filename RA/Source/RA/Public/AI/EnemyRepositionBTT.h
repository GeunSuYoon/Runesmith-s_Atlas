#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "EnemyRepositionBTT.generated.h"

/** 위치 고르기 방식 */
UENUM(BlueprintType)
enum class EEnemyRepositionMode : uint8
{
	/** 목표 둘레를 돈다: 지금 방위각에서 AngleStep(±AngleJitter)만큼 돌린 지점 (광산 거미) */
	Orbit,
	/** 거리를 유지한다: 목표 → 자신 방향으로 Distance 떨어진 지점 (거미줄 거미) */
	KeepDistance
};

/**
 * 목표 기준 이동 지점 고르기 (M2-4, 본문 T015). 결과를 ResultLocationKey에 쓰고 바로 끝난다. 이동은 BT의 MoveTo 표준 노드가 한다.
 *
 * 동작 계약 (ExecuteTask)
 * - TargetActorKey의 액터가 없으면 Failed.
 * - 목표 위치 T, 자신 위치 S, 방위각 A = atan2(S - T).
 *   Orbit: A' = A + AngleStep × (bAlternateDirection면 실행마다 부호를 바꿈, 아니면 +) + FRand(±AngleJitter)
 *   KeepDistance: A' = A + FRand(±AngleJitter)
 *   후보 = T + (cos A', sin A') × Distance. UNavigationSystemV1::ProjectPointToNavigation(ProjectExtent)으로 내비 위에 올린다.
 *   실패하면 Distance를 절반씩 줄여 최대 3번 다시 시도하고, 모두 실패하면 Failed.
 * - 성공하면 ResultLocationKey(Vector)에 쓰고 Succeeded.
 * - 노드 메모리에 지난 방향 부호를 둔다.
 * 수치는 BT 에셋의 노드 Details에서 바꾼다(종마다 BT 에셋이 다르다).
 */
UCLASS()
class RA_API UEnemyRepositionBTT : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UEnemyRepositionBTT();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;

protected:
	UPROPERTY(EditAnywhere, Category = "Reposition")
	EEnemyRepositionMode Mode = EEnemyRepositionMode::Orbit;

	/** 목표에서 떨어질 거리(cm) */
	UPROPERTY(EditAnywhere, Category = "Reposition", meta = (ClampMin = "0"))
	float Distance = 350.f;

	/** Orbit 한 번에 도는 각도(도) */
	UPROPERTY(EditAnywhere, Category = "Reposition", meta = (EditCondition = "Mode == EEnemyRepositionMode::Orbit"))
	float AngleStep = 60.f;

	/** Orbit 방향을 실행마다 번갈아 바꾼다 */
	UPROPERTY(EditAnywhere, Category = "Reposition", meta = (EditCondition = "Mode == EEnemyRepositionMode::Orbit"))
	bool bAlternateDirection = false;

	/** 방위각 무작위 흔들림(도) */
	UPROPERTY(EditAnywhere, Category = "Reposition", meta = (ClampMin = "0"))
	float AngleJitter = 20.f;

	/** 내비 투영 범위 */
	UPROPERTY(EditAnywhere, Category = "Reposition")
	FVector ProjectExtent = FVector(200.f, 200.f, 300.f);

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector ResultLocationKey;
};
