#include "Subsystem/ObjectPoolSubsys.h"
#include "Framework/RAProfiling.h"

#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "HAL/PlatformTime.h"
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

void UObjectPoolSubsys::WarmupAsync(const TArray<FPoolWarmupEntry>& Entries, TFunction<void()> OnFinished)
{
	WarmupAsync(Entries, TArray<TSoftObjectPtr<UNiagaraSystem>>(), MoveTemp(OnFinished));
}

void UObjectPoolSubsys::WarmupAsync(const TArray<FPoolWarmupEntry>& Entries, const TArray<TSoftObjectPtr<UNiagaraSystem>>& Effects, TFunction<void()> OnFinished)
{
	if ((!IsPoolingEnabled() || Entries.IsEmpty()) && Effects.IsEmpty())
	{
		if (!bAsyncWarmupActive)
		{
			if (OnFinished)
			{
				OnFinished();
			}
			return;
		}
	}

	if (OnFinished)
	{
		WarmupCallbacks.Add(MoveTemp(OnFinished));
	}
	TArray<FSoftObjectPath> ToLoad;
	for (const FPoolWarmupEntry& Entry : Entries)
	{
		if (!Entry.ActorClass.IsNull() && Entry.Count > 0)
		{
			PendingWarmups.Add({ Entry.ActorClass, Entry.Count, false });
			ToLoad.AddUnique(Entry.ActorClass.ToSoftObjectPath());
		}
	}
	for (const TSoftObjectPtr<UNiagaraSystem>& Effect : Effects)
	{
		if (!Effect.IsNull())
		{
			PendingEffects.AddUnique(Effect);
			ToLoad.AddUnique(Effect.ToSoftObjectPath());
		}
	}
	if (!IsPoolingEnabled())
	{
		PendingWarmups.Reset();
	}
	if (bAsyncWarmupActive)
	{
		return;
	}

	bAsyncWarmupActive = true;
	AsyncCreated = 0;
	AsyncStartTime = FPlatformTime::Seconds();
	RA_PROFILE_MARK(TEXT("RA PoolWarmupBegin"));

	// 클래스(와 그 메시·머티리얼)를 먼저 비동기로 불러온다. 다 오면 프레임마다 나눠 만든다.
	WarmupLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(ToLoad, FStreamableDelegate::CreateWeakLambda(this, [this]()
	{
		StartAsyncSpawning();
	}));
	if (!WarmupLoadHandle.IsValid())
	{
		StartAsyncSpawning();
	}
}

void UObjectPoolSubsys::StartAsyncSpawning()
{
	if (!WarmupTicker.IsValid())
	{
		WarmupTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UObjectPoolSubsys::TickAsyncWarmup));
	}
}

bool UObjectPoolSubsys::TickAsyncWarmup(float DeltaTime)
{
	RA_PROFILE_SCOPE(RA_PoolWarmupSlice);
	const double BudgetSeconds = GetDefault<UObjectPoolDS>()->WarmupFrameBudgetMs / 1000.0;
	const double SliceStart = FPlatformTime::Seconds();
	const FTransform Storage(GetDefault<UObjectPoolDS>()->StorageLocation);
	TGuardValue<bool> WarmingGuard(bWarmingUp, true);

	bool bSpawnedAny = false;
	while (!PendingWarmups.IsEmpty())
	{
		FPendingWarmup& Job = PendingWarmups[0];
		UClass* ActorClass = Job.ActorClass.Get();
		if (!Job.bCounted)
		{
			if (!ActorClass)
			{
				ActorClass = Job.ActorClass.LoadSynchronous();
			}
			if (!ActorClass || !ActorClass->ImplementsInterface(UPoolableIntf::StaticClass()))
			{
				UE_LOG(LogObjectPool, Warning, TEXT("웜업 건너뜀: %s (클래스가 없거나 IPoolableIntf 미구현)"), *Job.ActorClass.ToString());
				PendingWarmups.RemoveAt(0);
				continue;
			}
			Job.Remaining -= GetFreeCount(ActorClass);
			Job.bCounted = true;
		}
		if (Job.Remaining <= 0)
		{
			PendingWarmups.RemoveAt(0);
			continue;
		}

		// 예산을 넘었으면 다음 프레임으로(한 프레임에 최소 하나는 만든다)
		if (bSpawnedAny && BudgetSeconds > 0.0 && FPlatformTime::Seconds() - SliceStart >= BudgetSeconds)
		{
			return true;
		}

		if (AActor* Actor = SpawnNew(ActorClass, Storage, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			IPoolableIntf::Execute_OnPoolWarmup(Actor);
			StoreActor(Actor);
			++AsyncCreated;
		}
		--Job.Remaining;
		bSpawnedAny = true;
	}

	if (TickEffectPrewarm())
	{
		return true;
	}

	FinishAsyncWarmup();
	WarmupTicker.Reset();
	return false;
}

bool UObjectPoolSubsys::TickEffectPrewarm()
{
	if (PendingEffects.IsEmpty() && PrewarmComponents.IsEmpty())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!PendingEffects.IsEmpty())
	{
		RA_PROFILE_SCOPE(RA_EffectPrewarmSpawn);
		// 카메라 앞(화면 안)에 띄워야 실제로 그려져 셰이더가 준비된다. 로딩 화면 위젯이 덮고 있어 보이지 않는다.
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		if (APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr)
		{
			PC->GetPlayerViewPoint(Location, Rotation);
			Location += Rotation.Vector() * GetDefault<UObjectPoolDS>()->EffectPrewarmDistance;
		}
		for (const TSoftObjectPtr<UNiagaraSystem>& Effect : PendingEffects)
		{
			UNiagaraSystem* System = Effect.Get() ? Effect.Get() : Effect.LoadSynchronous();
			if (UNiagaraComponent* Component = System && World ? UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System, Location, Rotation, FVector(1.f), false, true, ENCPoolMethod::None, false) : nullptr)
			{
				PrewarmComponents.Add(Component);
			}
		}
		UE_LOG(LogObjectPool, Log, TEXT("이펙트 예열: %d개 띄움"), PrewarmComponents.Num());
		PendingEffects.Reset();
		EffectFramesLeft = GetDefault<UObjectPoolDS>()->EffectPrewarmFrames;
		return true;
	}

	if (--EffectFramesLeft > 0)
	{
		return true;
	}
	for (const TWeakObjectPtr<UNiagaraComponent>& Component : PrewarmComponents)
	{
		if (Component.IsValid())
		{
			Component->DestroyComponent();
		}
	}
	PrewarmComponents.Reset();
	return false;
}

void UObjectPoolSubsys::FinishAsyncWarmup()
{
	bAsyncWarmupActive = false;
	WarmupLoadHandle.Reset();
	RA_PROFILE_MARK(TEXT("RA PoolWarmupEnd"));
	UE_LOG(LogObjectPool, Log, TEXT("나눠 웜업 끝: %d개 만듦, %.0fms 걸림"), AsyncCreated, (FPlatformTime::Seconds() - AsyncStartTime) * 1000.0);
	TArray<TFunction<void()>> Callbacks = MoveTemp(WarmupCallbacks);
	WarmupCallbacks.Reset();
	for (TFunction<void()>& Callback : Callbacks)
	{
		Callback();
	}
}

bool UObjectPoolSubsys::IsPooledActor(const AActor* Actor)
{
	const UWorld* World = Actor ? Actor->GetWorld() : nullptr;
	const UObjectPoolSubsys* Pool = World ? World->GetSubsystem<UObjectPoolSubsys>() : nullptr;
	return Pool && Pool->IsInPool(Actor);
}

bool UObjectPoolSubsys::IsWarmupPending(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UObjectPoolSubsys* Pool = World ? World->GetSubsystem<UObjectPoolSubsys>() : nullptr;
	return Pool && Pool->IsWarmupPending();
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
	FTSTicker::GetCoreTicker().RemoveTicker(WarmupTicker);
	WarmupTicker.Reset();
	if (WarmupLoadHandle.IsValid())
	{
		WarmupLoadHandle->CancelHandle();
		WarmupLoadHandle.Reset();
	}
	PendingWarmups.Reset();
	WarmupCallbacks.Reset();
	PendingEffects.Reset();
	PrewarmComponents.Reset();
	bAsyncWarmupActive = false;
	FreeActors.Reset();
	FreeSet.Reset();
	Super::Deinitialize();
}
