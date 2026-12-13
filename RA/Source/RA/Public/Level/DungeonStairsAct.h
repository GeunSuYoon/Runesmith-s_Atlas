#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "Interface/PoolableIntf.h"
#include "DungeonStairsAct.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * 층 사이 계단. UDungeonSubsys::SpawnLayoutModules가 아래층 계단 칸(Exit)에 내려가는 계단을,
 * 2층부터는 입구 칸에 올라가는 계단을 칸 중심에 스폰하고 InitializeStairs로 방향과 목적 층을 넘긴다.
 * InteractSphere 안에서 조사 키(E)를 누르면 UDungeonSubsys::RequestFloorChange로 목적 층으로 옮긴다.
 * 기본 모습은 바닥에 깐 색 판(충돌 없음)이다. 메시는 이 클래스를 상속한 블루프린트에서 바꾸고 던전 정의의 StairsClass에 넣는다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonStairsAct : public AActor, public IInteractIntf, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다

	ADungeonStairsAct();

	/** 스폰 직후 부른다. bDown이면 내려가는 계단 */
	void InitializeStairs(bool bInDown, int32 InTargetFloor);

	UFUNCTION(BlueprintPure, Category = "Stairs")
	bool IsDown() const { return bDown; }

	UFUNCTION(BlueprintPure, Category = "Stairs")
	int32 GetTargetFloor() const { return TargetFloor; }

	/** 다른 층에서 이 계단으로 도착할 때 플레이어를 둘 자리(바닥 높이)와 방향. ArrivalOffset·ArrivalYaw를 계단 기준으로 적용한다 */
	FTransform GetArrivalTransform() const;

	// IInteractIntf
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

protected:
	/** 상호작용 안내 문구 (내려가는 계단 / 올라가는 계단) */
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	FText DownLabel = NSLOCTEXT("Interact", "StairsDown", "아래층으로");

	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	FText UpLabel = NSLOCTEXT("Interact", "StairsUp", "위층으로");

	virtual void BeginPlay() override;

	/** 방향이 정해진 뒤 불린다. 블루프린트에서 방향별 모습을 바꾼다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Stairs")
	void OnStairsInitialized();

	/** 메시 머티리얼에 "Color" 벡터 파라미터가 있으면 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Stairs")
	FLinearColor DownColor = FLinearColor(0.45f, 0.2f, 0.65f);

	UPROPERTY(EditDefaultsOnly, Category = "Stairs")
	FLinearColor UpColor = FLinearColor(0.2f, 0.65f, 0.6f);

	/** 도착 자리: 계단 기준 위치(바닥 높이, 0이면 계단 판 가운데) */
	UPROPERTY(EditDefaultsOnly, Category = "Stairs|Arrival")
	FVector ArrivalOffset = FVector::ZeroVector;

	/** 도착했을 때 바라볼 방향: 계단 방향 기준 Yaw(도) */
	UPROPERTY(EditDefaultsOnly, Category = "Stairs|Arrival")
	float ArrivalYaw = 0.f;

private:
	void ApplyColor();

	UPROPERTY(VisibleAnywhere, Category = "Stairs")
	TObjectPtr<USceneComponent> Root;

	/** 계단 모습 (임시: 엔진 큐브를 납작하게 깐 판, 충돌 없음) */
	UPROPERTY(VisibleAnywhere, Category = "Stairs")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 사용 범위. 플레이어 캡슐이 이 구와 겹치면 E로 층을 옮긴다. */
	UPROPERTY(VisibleAnywhere, Category = "Stairs")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleInstanceOnly, Category = "Stairs")
	bool bDown = true;

	UPROPERTY(VisibleInstanceOnly, Category = "Stairs")
	int32 TargetFloor = INDEX_NONE;
};
