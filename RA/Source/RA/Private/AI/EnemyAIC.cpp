#include "AI/EnemyAIC.h"

#include "BrainComponent.h"
#include "Enemy/EnemyChar.h"

AEnemyAIC::AEnemyAIC()
{
}

void AEnemyAIC::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// T015: AEnemyChar::GetBehaviorTree()가 있으면 RunBehaviorTree
}

void AEnemyAIC::OnUnPossess()
{
	// T015: BrainComponent StopLogic
	Super::OnUnPossess();
}
