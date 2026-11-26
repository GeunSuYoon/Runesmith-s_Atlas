#include "Subsystem/EnemyTelegraphSubsys.h"

#include "Engine/World.h"
#include "Enemy/EnemyTelegraphAct.h"

void UEnemyTelegraphSubsys::Deinitialize()
{
	for (const TWeakObjectPtr<AEnemyTelegraphAct>& Telegraph : ActiveTelegraphs)
	{
		if (AEnemyTelegraphAct* Actor = Telegraph.Get())
		{
			Actor->Destroy();
		}
	}
	ActiveTelegraphs.Reset();
	Super::Deinitialize();
}

AEnemyTelegraphAct* UEnemyTelegraphSubsys::ShowTelegraph(TSubclassOf<AEnemyTelegraphAct> Class, AActor* Owner,
	const FVector& Origin, const FVector& Direction, float Start, float Length, float Width, float Duration)
{
	UWorld* World = GetWorld();
	if (!World || !Class || Length <= 0.f)
	{
		return nullptr;
	}

	const FVector Forward = Direction.GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : Direction.GetSafeNormal2D();
	FActorSpawnParameters Params;
	Params.Owner = Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemyTelegraphAct* Telegraph = World->SpawnActor<AEnemyTelegraphAct>(Class, FTransform(Forward.Rotation(), Origin), Params);
	if (!Telegraph)
	{
		return nullptr;
	}

	Telegraph->SetShape(Start, Length, Width, Duration);
	ActiveTelegraphs.RemoveAll([](const TWeakObjectPtr<AEnemyTelegraphAct>& Entry) { return !Entry.IsValid(); });
	ActiveTelegraphs.Add(Telegraph);
	return Telegraph;
}

void UEnemyTelegraphSubsys::HideTelegraph(AEnemyTelegraphAct* Telegraph)
{
	if (IsValid(Telegraph))
	{
		ActiveTelegraphs.Remove(Telegraph);
		Telegraph->Destroy();
	}
}
