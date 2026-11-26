#include "AI/EnemyRepositionBTT.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "NavigationSystem.h"

namespace
{
	/** 노드 메모리. Orbit 방향 번갈아 바꾸기용 */
	struct FEnemyRepositionBTTMemory
	{
		float LastSign = 1.f;
	};
}

UEnemyRepositionBTT::UEnemyRepositionBTT()
{
	NodeName = TEXT("Enemy Reposition");

	TargetActorKey.SelectedKeyName = TEXT("TargetActor");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyRepositionBTT, TargetActorKey), AActor::StaticClass());
	ResultLocationKey.SelectedKeyName = TEXT("MoveLocation");
	ResultLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyRepositionBTT, ResultLocationKey));
}

EBTNodeResult::Type UEnemyRepositionBTT::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// T015: 헤더 동작 계약
	return EBTNodeResult::Failed;
}

uint16 UEnemyRepositionBTT::GetInstanceMemorySize() const
{
	return sizeof(FEnemyRepositionBTTMemory);
}
