#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PoolableIntf.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UPoolableIntf : public UInterface
{
	GENERATED_BODY()
};

/**
 * 오브젝트 풀(UObjectPoolSubsys)이 다시 쓰는 액터 (2026-12-13 사용자 결정).
 * 이 인터페이스를 구현한 액터만 풀에 들어가고, 아니면 Release가 그냥 지운다.
 *
 * 풀이 하는 일: 꺼낼 때 위치를 옮기고 숨김·충돌·틱을 되돌린 뒤 OnPoolAcquired, 넣을 때 OnPoolReleased 뒤 숨기고 충돌·틱을 끄고 보관 위치로 옮긴다.
 * 액터가 하는 일: OnPoolAcquired에서 BeginPlay 직후와 같은 상태로 되돌리고, OnPoolReleased에서 타이머·구독·등록을 푼다.
 * 꺼낼 때는 BeginPlay가 다시 불리지 않는다. 처음 한 번만 하는 설정은 BeginPlay에, 매번 되돌릴 상태는 OnPoolAcquired에 둔다.
 */
class RA_API IPoolableIntf
{
	GENERATED_BODY()

public:
	/** 웜업으로 처음 만들었을 때 한 번(보관 위치, 숨기기 전). 미리 컴포넌트를 만들어 둘 일이 있으면 여기서 한다 */
	UFUNCTION(BlueprintNativeEvent, Category = "Pool")
	void OnPoolWarmup();
	virtual void OnPoolWarmup_Implementation() {}

	/** 풀에서 꺼낸 직후(위치는 이미 옮겼다). 처음 상태로 되돌린다 */
	UFUNCTION(BlueprintNativeEvent, Category = "Pool")
	void OnPoolAcquired();
	virtual void OnPoolAcquired_Implementation() {}

	/** 풀에 넣기 직전. 진행 중인 일을 멈추고 구독·등록을 푼다 */
	UFUNCTION(BlueprintNativeEvent, Category = "Pool")
	void OnPoolReleased();
	virtual void OnPoolReleased_Implementation() {}
};
