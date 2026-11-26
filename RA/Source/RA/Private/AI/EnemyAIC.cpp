#include "AI/EnemyAIC.h"

#include "BrainComponent.h"
#include "Enemy/EnemyChar.h"

AEnemyAIC::AEnemyAIC()
{
}

void AEnemyAIC::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (const AEnemyChar* Enemy = Cast<AEnemyChar>(GetPawn()))
	{
		if (UBehaviorTree* Tree = Enemy->GetBehaviorTree())
		{
			RunBehaviorTree(Tree);
		}
	}
}

void AEnemyAIC::OnUnPossess()
{
	if (UBrainComponent* Brain = GetBrainComponent())
	{
		Brain->StopLogic(TEXT("Enemy unpossessed"));
	}
	ClearFocus(EAIFocusPriority::Gameplay);
	if (AEnemyChar* Enemy = Cast<AEnemyChar>(GetPawn()))
	{
		Enemy->SetCombatTarget(nullptr);
	}

	Super::OnUnPossess();
}
