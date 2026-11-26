#include "AI/EnemyTargetBTS.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "Enemy/EnemyChar.h"

UEnemyTargetBTS::UEnemyTargetBTS()
{
	NodeName = TEXT("Enemy Target");
	Interval = 0.1f;
	RandomDeviation = 0.f;

	TargetActorKey.SelectedKeyName = TEXT("TargetActor");
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, TargetActorKey), AActor::StaticClass());
	TargetDistanceKey.SelectedKeyName = TEXT("TargetDistance");
	TargetDistanceKey.AddFloatFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, TargetDistanceKey));
	InAttackRangeKey.SelectedKeyName = TEXT("InAttackRange");
	InAttackRangeKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, InAttackRangeKey));
	CanActKey.SelectedKeyName = TEXT("CanAct");
	CanActKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, CanActKey));
	IsAttackingKey.SelectedKeyName = TEXT("IsAttacking");
	IsAttackingKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, IsAttackingKey));
}

void UEnemyTargetBTS::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	// T015: 헤더 동작 계약 1~4
}
