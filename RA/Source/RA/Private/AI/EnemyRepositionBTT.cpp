#include "AI/EnemyRepositionBTT.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Enemy/EnemyChar.h"
#include "RA.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"

namespace
{
	struct FEnemyRepositionBTTMemory
	{
		bool bReverseDirection;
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
	const AAIController* AI = OwnerComp.GetAIOwner();
	const APawn* Pawn = AI ? AI->GetPawn() : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Pawn || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	const AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
	if (!IsValid(Target) || !NavSystem)
	{
		return EBTNodeResult::Failed;
	}

	float UsedDistance = Distance;
	float UsedAngleStep = AngleStep;
	if (const AEnemyChar* Enemy = bUseEnemyValues ? Cast<AEnemyChar>(Pawn) : nullptr)
	{
		UsedDistance = Mode == EEnemyRepositionMode::Orbit ? Enemy->GetOrbitDistance() : Enemy->GetKeepDistance();
		UsedAngleStep = Enemy->GetOrbitAngleStep();
	}

	const FVector TargetLocation = Target->GetActorLocation();
	const FVector FromTarget = Pawn->GetActorLocation() - TargetLocation;
	double Angle = FMath::Atan2(FromTarget.Y, FromTarget.X);
	if (Mode == EEnemyRepositionMode::Orbit)
	{
		FEnemyRepositionBTTMemory* Memory = CastInstanceNodeMemory<FEnemyRepositionBTTMemory>(NodeMemory);
		const float SignedStep = bAlternateDirection && Memory->bReverseDirection ? -UsedAngleStep : UsedAngleStep;
		Angle += FMath::DegreesToRadians(SignedStep);
		if (bAlternateDirection)
		{
			Memory->bReverseDirection = !Memory->bReverseDirection;
		}
	}
	Angle += FMath::DegreesToRadians(FMath::FRandRange(-AngleJitter, AngleJitter));

	const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
	float CandidateDistance = UsedDistance;
	constexpr int32 MaxProjectionRetries = 3;
	for (int32 Attempt = 0; Attempt <= MaxProjectionRetries; ++Attempt)
	{
		const FVector Candidate = TargetLocation + Direction * CandidateDistance;
		FNavLocation Projected;
		if (NavSystem->ProjectPointToNavigation(Candidate, Projected, ProjectExtent, &Pawn->GetNavAgentPropertiesRef()))
		{
			UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s reposition %s: from target %.0f -> %.0f"), *Pawn->GetName(),
				Mode == EEnemyRepositionMode::Orbit ? TEXT("Orbit") : TEXT("Keep"),
				FVector::Dist2D(Pawn->GetActorLocation(), TargetLocation), FVector::Dist2D(Projected.Location, TargetLocation));
			return Blackboard->SetValue<UBlackboardKeyType_Vector>(ResultLocationKey.SelectedKeyName, Projected.Location)
				? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
		}
		CandidateDistance *= 0.5f;
	}
	return EBTNodeResult::Failed;
}

uint16 UEnemyRepositionBTT::GetInstanceMemorySize() const
{
	return sizeof(FEnemyRepositionBTTMemory);
}
