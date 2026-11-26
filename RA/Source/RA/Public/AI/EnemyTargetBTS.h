#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "EnemyTargetBTS.generated.h"

/**
 * 적 목표·상태 갱신 서비스 (M2-4, 본문 T015). BT 루트 바로 아래 컴포지트에 붙인다(Interval 기본 0.1초).
 *
 * 동작 계약 (TickNode, 폰이 AEnemyChar일 때)
 * 1. 목표: 플레이어 폰(UGameplayStatics::GetPlayerPawn 0)이 살아 있고(ASC State.Dead 없음)
 *    - 목표가 없을 때: 수평 거리 ≤ DetectRadius이고 (RequiresLineOfSight면 Visibility 라인 트레이스가 막히지 않으면) 목표로 잡는다.
 *    - 목표가 있을 때: 수평 거리 > LoseTargetRadius거나 죽으면 놓는다.
 *    Enemy->SetCombatTarget과 TargetActorKey를 같이 갱신한다.
 * 2. TargetDistanceKey = 목표까지 수평 거리(없으면 큰 값), InAttackRangeKey = 목표가 있고 거리 ≤ AttackRange.
 * 3. CanActKey = Enemy->CanAct() (경직·기절·넉백·사망이 아님). false가 되면 BT의 블랙보드 데코레이터(Observer Aborts Both)가
 *    행동 가지를 끊는다(진행 중인 공격은 AEnemyChar가 이미 취소한다).
 *    IsAttackingKey = 주인 ASC가 Ability.EnemyAttack 태그를 가짐(공격 GA 진행 중). 참고용 키이며 공격 태스크가 끝을 직접 기다린다.
 *    TooCloseKey(블랙보드에 있을 때만) = 목표가 있고 거리 < Enemy->GetRetreatDistance() (0이면 항상 false).
 * 4. 바라보기: CanAct이고 공격 중이 아니며 목표가 있으면 SetFocus(목표), 아니면 ClearFocus(Gameplay).
 * 키 이름은 노드 Details에서 고른다(BB_Enemy 기준 이름은 기본값).
 */
UCLASS()
class RA_API UEnemyTargetBTS : public UBTService
{
	GENERATED_BODY()

public:
	UEnemyTargetBTS();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetDistanceKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector InAttackRangeKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector CanActKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector IsAttackingKey;

	/** 목표가 있고 거리 < Enemy->GetRetreatDistance()면 true (적마다·던전마다 다른 물러남 거리). 블랙보드에 키가 없으면 쓰지 않는다 */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TooCloseKey;
};
