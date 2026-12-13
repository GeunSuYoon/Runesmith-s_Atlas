#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "Interface/PoolableIntf.h"
#include "DungeonReturnAct.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * 귀환 지점 (README 2장 "입구로 돌아가는 길은 항상 열려 있다"). 1층 입구 칸에만 놓인다.
 * UDungeonSubsys::SpawnLayoutModules가 1층(FloorIndex 0) 지형일 때 입구 칸 중심 + ReturnOffset에 스폰한다.
 * 클래스는 던전 정의의 ReturnClass, 비면 이 클래스 기본 모습.
 * InteractSphere 안에서 E → OnReturnRequested(BP 연출) → UExpeditionSubsys::FinishExpedition(폰, true).
 * 기본 모습은 계단처럼 바닥에 깐 색 판(충돌 없음)이다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonReturnAct : public AActor, public IInteractIntf, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다

	ADungeonReturnAct();

	/** 입구 칸 중심에서 이만큼 옮겨 놓는다(입구에 선 플레이어와 겹치지 않게). UDungeonSubsys가 스폰 위치에 더한다. */
	const FVector& GetSpawnOffset() const { return ReturnOffset; }

	// IInteractIntf
	/** 살아 있는 폰이면 true (State.Dead 태그가 없을 때) */
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

protected:
	/** 상호작용 안내 문구 */
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	FText InteractLabel = NSLOCTEXT("Interact", "Return", "거점으로 귀환");

	virtual void BeginPlay() override;

	/** 귀환 직전에 불린다. 블루프린트 연출용 (레벨 전환 전에 같은 프레임 안에서 불린다) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Return")
	void OnReturnRequested(APawn* InstigatorPawn);

	/** 메시 머티리얼에 "Color" 벡터 파라미터가 있으면 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Return")
	FLinearColor ReturnColor = FLinearColor(0.95f, 0.85f, 0.3f);

	/** 입구 칸 중심 기준 스폰 오프셋 (cm, 그리드 원점 회전 기준) */
	UPROPERTY(EditDefaultsOnly, Category = "Return")
	FVector ReturnOffset = FVector(-500.f, 0.f, 0.f);

private:
	UPROPERTY(VisibleAnywhere, Category = "Return")
	TObjectPtr<USceneComponent> Root;

	/** 모습 (임시: 엔진 큐브를 납작하게 깐 판, 충돌 없음) */
	UPROPERTY(VisibleAnywhere, Category = "Return")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 사용 범위. 플레이어 캡슐이 이 구와 겹치면 E로 귀환한다. */
	UPROPERTY(VisibleAnywhere, Category = "Return")
	TObjectPtr<USphereComponent> InteractSphere;
};
