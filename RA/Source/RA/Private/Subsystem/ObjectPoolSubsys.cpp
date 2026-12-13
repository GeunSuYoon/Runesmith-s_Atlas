#include "Subsystem/ObjectPoolSubsys.h"
#include "Framework/RAProfiling.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Interface/PoolableIntf.h"

DEFINE_LOG_CATEGORY_STATIC(LogObjectPool, Log, All);

bool UObjectPoolSubsys::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UObjectPoolSubsys::IsPoolingEnabled() const
{
	return GetDefault<UObjectPoolDS>()->bEnablePooling;
}

AActor* UObjectPoolSubsys::SpawnNew(UClass* ActorClass, const FTransform& Transform, ESpawnActorCollisionHandlingMethod CollisionHandling)
{
	UWorld* World = GetWorld();
	if (!World || !ActorClass)
	{
		return nullptr;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = CollisionHandling;
	return World->SpawnActor<AActor>(ActorClass, Transform, SpawnParams);
}

AActor* UObjectPoolSubsys::AcquireActor(UClass* ActorClass, const FTransform& Transform, ESpawnActorCollisionHandlingMethod CollisionHandling)
{
	RA_PROFILE_SCOPE(RA_PoolAcquire);
	if (!ActorClass)
	{
		return nullptr;
	}

	if (IsPoolingEnabled())
	{
		if (TArray<TWeakObjectPtr<AActor>>* Free = FreeActors.Find(ActorClass))
		{
			while (Free->Num() > 0)
			{
				AActor* Actor = Free->Pop(EAllowShrinking::No).Get();
				if (!IsValid(Actor) || Actor->IsActorBeingDestroyed())
				{
					continue;
				}
				FreeSet.Remove(Actor);

				Actor->SetActorTransform(Transform, false, nullptr, ETeleportType::ResetPhysics);
				Actor->SetActorEnableCollision(true);
				Actor->SetActorHiddenInGame(false);
				Actor->SetActorTickEnabled(Actor->PrimaryActorTick.bStartWithTickEnabled);
				Actor->ForEachComponent(false, [](UActorComponent* Component)
				{
					Component->SetComponentTickEnabled(Component->PrimaryComponentTick.bStartWithTickEnabled);
				});
				IPoolableIntf::Execute_OnPoolAcquired(Actor);
				return Actor;
			}
		}
	}

	return SpawnNew(ActorClass, Transform, CollisionHandling);
}

void UObjectPoolSubsys::StoreActor(AActor* Actor)
{
	IPoolableIntf::Execute_OnPoolReleased(Actor);
	Actor->SetActorHiddenInGame(true);
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);
	// 쉬는 동안 이동·애니메이션 등 컴포넌트 틱도 멈춘다(보관 위치에서 떨어지지 않게).
	Actor->ForEachComponent(false, [](UActorComponent* Component)
	{
		Component->SetComponentTickEnabled(false);
	});
	Actor->SetActorLocation(GetDefault<UObjectPoolDS>()->StorageLocation, false, nullptr, ETeleportType::ResetPhysics);

	FreeActors.FindOrAdd(Actor->GetClass()).Add(Actor);
	FreeSet.Add(Actor);
}

void UObjectPoolSubsys::ReleaseActor(AActor* Actor)
{
	RA_PROFILE_SCOPE(RA_PoolRelease);
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed() || IsInPool(Actor))
	{
		return;
	}
	if (!IsPoolingEnabled() || Actor->GetWorld() != GetWorld() || !Actor->Implements<UPoolableIntf>())
	{
		Actor->Destroy();
		return;
	}
	StoreActor(Actor);
}

void UObjectPoolSubsys::ReleaseOrDestroy(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}
	UWorld* World = Actor->GetWorld();
	if (UObjectPoolSubsys* Pool = World ? World->GetSubsystem<UObjectPoolSubsys>() : nullptr)
	{
		Pool->ReleaseActor(Actor);
	}
	else
	{
		Actor->Destroy();
	}
}

void UObjectPoolSubsys::Warmup(const TArray<FPoolWarmupEntry>& Entries)
{
	RA_PROFILE_SCOPE(RA_PoolWarmup);
	if (!IsPoolingEnabled())
	{
		return;
	}

	const FTransform Storage(GetDefault<UObjectPoolDS>()->StorageLocation);
	int32 Created = 0;
	TGuardValue<bool> WarmingGuard(bWarmingUp, true);
	for (const FPoolWarmupEntry& Entry : Entries)
	{
		UClass* ActorClass = Entry.ActorClass.LoadSynchronous();
		if (!ActorClass || !ActorClass->ImplementsInterface(UPoolableIntf::StaticClass()))
		{
			UE_LOG(LogObjectPool, Warning, TEXT("웜업 건너뜀: %s (클래스가 없거나 IPoolableIntf 미구현)"), *Entry.ActorClass.ToString());
			continue;
		}
		const int32 Missing = Entry.Count - GetFreeCount(ActorClass);
		for (int32 Index = 0; Index < Missing; ++Index)
		{
			if (AActor* Actor = SpawnNew(ActorClass, Storage, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				IPoolableIntf::Execute_OnPoolWarmup(Actor);
				StoreActor(Actor);
				++Created;
			}
		}
	}
	UE_LOG(LogObjectPool, Log, TEXT("웜업: %d개 만듦 (목록 %d줄)"), Created, Entries.Num());
}

bool UObjectPoolSubsys::IsWarmingUp(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UObjectPoolSubsys* Pool = World ? World->GetSubsystem<UObjectPoolSubsys>() : nullptr;
	return Pool && Pool->IsWarmingUp();
}

bool UObjectPoolSubsys::IsInPool(const AActor* Actor) const
{
	return Actor && FreeSet.Contains(Actor);
}

int32 UObjectPoolSubsys::GetFreeCount(UClass* ActorClass) const
{
	const TArray<TWeakObjectPtr<AActor>>* Free = FreeActors.Find(ActorClass);
	return Free ? Free->Num() : 0;
}

void UObjectPoolSubsys::Deinitialize()
{
	FreeActors.Reset();
	FreeSet.Reset();
	Super::Deinitialize();
}
