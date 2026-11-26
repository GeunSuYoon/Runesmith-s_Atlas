#include "AI/EnemyTargetBTS.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "RA.h"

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
	TooCloseKey.SelectedKeyName = TEXT("TooClose");
	TooCloseKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UEnemyTargetBTS, TooCloseKey));
}

void UEnemyTargetBTS::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AI = OwnerComp.GetAIOwner();
	AEnemyChar* Enemy = AI ? Cast<AEnemyChar>(AI->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Enemy || !Blackboard)
	{
		return;
	}

	APawn* Player = UGameplayStatics::GetPlayerPawn(Enemy, 0);
	AActor* Target = nullptr;
	float TargetDistance = TNumericLimits<float>::Max();
	if (IsValid(Player))
	{
		const UAbilitySystemComponent* PlayerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Player);
		if (!PlayerASC || !PlayerASC->HasMatchingGameplayTag(RATags::State_Dead))
		{
			const float Distance = FVector::Dist2D(Enemy->GetActorLocation(), Player->GetActorLocation());
			const bool bTracking = Enemy->GetCombatTarget() == Player;
			const float Radius = bTracking ? Enemy->GetLoseTargetRadius() : Enemy->GetDetectRadius();
			if (Distance <= Radius)
			{
				bool bVisible = true;
				if (!bTracking && Enemy->RequiresLineOfSight())
				{
					FVector Eyes;
					FRotator ViewRotation;
					Enemy->GetActorEyesViewPoint(Eyes, ViewRotation);
					FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyTargetLOS), false, Enemy);
					QueryParams.AddIgnoredActor(Player);
					bVisible = !Enemy->GetWorld()->LineTraceTestByChannel(Eyes, Player->GetActorLocation(), ECC_Visibility, QueryParams);
				}
				if (bVisible)
				{
					Target = Player;
					TargetDistance = Distance;
				}
			}
		}
	}

	const UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
	const bool bCanAct = Enemy->CanAct();
	const bool bIsAttacking = EnemyASC && EnemyASC->HasMatchingGameplayTag(RATags::Ability_EnemyAttack);
	Enemy->SetCombatTarget(Target);

	Blackboard->PauseObserverNotifications();
	Blackboard->SetValueAsObject(TargetActorKey.SelectedKeyName, Target);
	Blackboard->SetValueAsFloat(TargetDistanceKey.SelectedKeyName, TargetDistance);
	Blackboard->SetValueAsBool(InAttackRangeKey.SelectedKeyName, Target && TargetDistance <= Enemy->GetAttackRange());
	Blackboard->SetValueAsBool(CanActKey.SelectedKeyName, bCanAct);
	Blackboard->SetValueAsBool(IsAttackingKey.SelectedKeyName, bIsAttacking);
	if (Blackboard->GetKeyID(TooCloseKey.SelectedKeyName) != FBlackboard::InvalidKey)
	{
		const float RetreatDistance = Enemy->GetRetreatDistance();
		const bool bTooClose = Target && RetreatDistance > 0.f && TargetDistance < RetreatDistance;
		if (bTooClose != Blackboard->GetValueAsBool(TooCloseKey.SelectedKeyName))
		{
			UE_LOG(LogRA, Log, TEXT("[EnemyAI] %s TooClose %s (dist %.0f, retreat %.0f)"), *Enemy->GetName(),
				bTooClose ? TEXT("ON") : TEXT("off"), TargetDistance, RetreatDistance);
		}
		Blackboard->SetValueAsBool(TooCloseKey.SelectedKeyName, bTooClose);
	}

	if (bCanAct && !bIsAttacking && Target)
	{
		AI->SetFocus(Target, EAIFocusPriority::Gameplay);
	}
	else
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}

	Blackboard->ResumeObserverNotifications(true);
}
