#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/DungeonLayout.h"
#include "Interface/PoolableIntf.h"
#include "DungeonDoorAct.generated.h"

class UStaticMeshComponent;

/**
 * 전투 잠금 문 (2026-11-30 사용자 결정: 적이 있는 칸에 들어가면 문을 닫고, 전투가 끝나야 열린다).
 * UDungeonDefinitionDA::DoorClass가 가리키는 클래스다(비우면 이 클래스).
 *
 * 동작 계약
 * - UDungeonSubsys가 잠글 칸의 통로 변마다 경계 중앙(바닥 높이)에 스폰하고 InitializeDoor(칸, 방향)을 부른다.
 *   액터의 +X가 북·동쪽(또는 남·서쪽) 이웃 칸을 향하고, 메시는 DoorSize(X 두께, Y 폭, Z 높이)로 늘어난다.
 * - 충돌은 BlockAllDynamic: 플레이어와 적을 모두 막는다. ASC가 없어 무기 판정 대상이 아니다.
 * - 칸의 적이 모두 죽으면 UDungeonSubsys가 OpenDoor → OnDoorOpened(BP 연출) → 제거.
 * - 크기·색은 BP 기본값에서 바꾼다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonDoorAct : public AActor, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다

	ADungeonDoorAct();

	void InitializeDoor(FIntPoint InCoord, EDungeonDir InDir);

	/** 문을 연다: OnDoorOpened 후 제거 */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void OpenDoor();

	FIntPoint GetCoord() const { return Coord; }
	EDungeonDir GetDir() const { return Dir; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 문이 열릴 때(제거 직전) BP 연출 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnDoorOpened();

	/** 문 크기 (cm): X 두께, Y 폭(통로 폭보다 조금 크게), Z 높이 */
	UPROPERTY(EditDefaultsOnly, Category = "Door")
	FVector DoorSize = FVector(40.f, 540.f, 610.f);

	UPROPERTY(EditDefaultsOnly, Category = "Door")
	FLinearColor DoorColor = FLinearColor(0.55f, 0.1f, 0.08f);

private:
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleInstanceOnly, Category = "Door")
	FIntPoint Coord = FIntPoint(INDEX_NONE, INDEX_NONE);

	UPROPERTY(VisibleInstanceOnly, Category = "Door")
	EDungeonDir Dir = EDungeonDir::North;
};
