#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/ObjectPoolDS.h"
#include "Containers/Ticker.h"
#include "ObjectPoolSubsys.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;

/**
 * 액터 오브젝트 풀 (2026-12-13 사용자 결정: 던전의 적·성소·표식·문·계단·칸 모듈을 다시 쓴다).
 *
 * - AcquireActor: 그 클래스의 빈 액터가 있으면 꺼내 옮기고(숨김·충돌·틱 복구 → IPoolableIntf::OnPoolAcquired), 없으면 새로 스폰한다.
 * - ReleaseActor: IPoolableIntf를 구현한 액터는 OnPoolReleased → 숨김·충돌·틱 끄기 → 보관 위치로 옮겨 다시 쓴다. 아니면 Destroy.
 * - Warmup: 던전 정의 PoolWarmup의 클래스를 개수만큼 미리 만들어 둔다(로딩 화면 동안 한 번에).
 * 같은 월드 안에서만 다시 쓴다. 맵을 옮기면 풀도 월드와 함께 사라진다.
 * 끄기(UObjectPoolDS::bEnablePooling = false)면 AcquireActor = 스폰, ReleaseActor = Destroy.
 */
UCLASS()
class RA_API UObjectPoolSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** 풀에서 꺼내거나 새로 만든다. 실패하면 nullptr */
	AActor* AcquireActor(UClass* ActorClass, const FTransform& Transform,
		ESpawnActorCollisionHandlingMethod CollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	template <typename T>
	T* Acquire(UClass* ActorClass, const FTransform& Transform,
		ESpawnActorCollisionHandlingMethod CollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn)
	{
		return Cast<T>(AcquireActor(ActorClass, Transform, CollisionHandling));
	}

	/** 풀에 돌려 넣는다(풀에 넣을 수 없는 액터는 지운다). 이미 풀에 있으면 아무 일도 하지 않는다 */
	void ReleaseActor(AActor* Actor);

	/** 풀이 없을 수도 있는 곳에서 쓰는 도우미: 풀이 있으면 Release, 없으면 Destroy */
	static void ReleaseOrDestroy(AActor* Actor);

	/** 목록의 클래스를 개수만큼 미리 만들어 둔다(모자란 만큼만). 한 프레임에 다 만든다 — 로딩 화면이 덮고 있을 때 부른다 */
	void Warmup(const TArray<FPoolWarmupEntry>& Entries);

	/**
	 * 나눠 웜업 (2026-12-13): 클래스를 비동기로 불러온 뒤 프레임마다 UObjectPoolDS::WarmupFrameBudgetMs만큼씩 만든다.
	 * 끝나면(또는 풀링이 꺼져 있으면 바로) OnFinished를 부른다. 진행 중에 다시 부르면 목록을 뒤에 더한다.
	 */
	void WarmupAsync(const TArray<FPoolWarmupEntry>& Entries, TFunction<void()> OnFinished);

	/** 나눠 웜업 + 이펙트 예열: 액터를 다 만든 뒤 Effects를 카메라 앞에 UObjectPoolDS::EffectPrewarmFrames 프레임 동안 띄웠다가 지운다 */
	void WarmupAsync(const TArray<FPoolWarmupEntry>& Entries, const TArray<TSoftObjectPtr<UNiagaraSystem>>& Effects, TFunction<void()> OnFinished);

	/** 나눠 웜업이 아직 끝나지 않았는지 (로딩 화면이 이 동안 걷히지 않는다) */
	bool IsWarmupPending() const { return bAsyncWarmupActive; }
	static bool IsWarmupPending(const UObject* WorldContext);

	/** 웜업으로 만드는 중인지(이 동안 스폰된 액터는 BeginPlay에서 월드에 등록하지 않는다) */
	bool IsWarmingUp() const { return bWarmingUp; }
	static bool IsWarmingUp(const UObject* WorldContext);

	/** 풀에 들어 있는(지금 쉬는) 액터인지 */
	bool IsInPool(const AActor* Actor) const;

	/** 풀에 들어 있는(쉬는) 액터인지. 월드를 순회하며 액터를 찾는 곳(레이더·연출·측정)은 이 액터를 건너뛴다 */
	static bool IsPooledActor(const AActor* Actor);

	/** 이 클래스로 쉬는 액터 수 */
	int32 GetFreeCount(UClass* ActorClass) const;

	bool IsPoolingEnabled() const;

	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	AActor* SpawnNew(UClass* ActorClass, const FTransform& Transform, ESpawnActorCollisionHandlingMethod CollisionHandling);
	void StoreActor(AActor* Actor);

	/** 클래스별 쉬는 액터 */
	TMap<UClass*, TArray<TWeakObjectPtr<AActor>>> FreeActors;

	/** 쉬는 액터 빠른 확인용 */
	TSet<TObjectKey<AActor>> FreeSet;

	bool bWarmingUp = false;

	/** 나눠 웜업 */
	struct FPendingWarmup
	{
		TSoftClassPtr<AActor> ActorClass;
		int32 Remaining = 0;
		bool bCounted = false;
	};
	void StartAsyncSpawning();
	bool TickAsyncWarmup(float DeltaTime);
	void FinishAsyncWarmup();

	TArray<FPendingWarmup> PendingWarmups;
	TArray<TFunction<void()>> WarmupCallbacks;
	/** 예열할 이펙트와 띄워 둔 컴포넌트 */
	TArray<TSoftObjectPtr<UNiagaraSystem>> PendingEffects;
	TArray<TWeakObjectPtr<UNiagaraComponent>> PrewarmComponents;
	int32 EffectFramesLeft = 0;
	/** 이펙트 예열 한 프레임. 끝났으면 false */
	bool TickEffectPrewarm();
	TSharedPtr<struct FStreamableHandle> WarmupLoadHandle;
	FTSTicker::FDelegateHandle WarmupTicker;
	bool bAsyncWarmupActive = false;
	int32 AsyncCreated = 0;
	double AsyncStartTime = 0.0;
};
