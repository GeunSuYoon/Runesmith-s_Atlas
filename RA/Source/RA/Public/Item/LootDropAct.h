#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/PrimaryAssetId.h"
#include "LootDropAct.generated.h"

class UStaticMeshComponent;
class USphereComponent;

/**
 * 바닥에 떨어진 부산물 (M2-4, 본문 T015). 적이 죽을 때 AEnemyChar::SpawnDrops가 스폰한다.
 * 획득(배낭에 넣기)은 인벤토리(M2-5)에서 붙인다. 그때 IInteractIntf 또는 PickupSphere 겹침으로 획득하고,
 * 배낭이 가득 차면 교체 팝업(README 6.1)을 띄운다. 지금은 보이기만 하고 사라지지 않는다.
 *
 * 동작 계약
 * - 생성자: 루트 PickupSphere(겹침 전용, Pawn과 Overlap, PickupRadius), 그 아래 Mesh(충돌 없음, 엔진 구체 기본, DropColor).
 * - InitializeDrop(ItemId, Count): 값을 저장하고 OnDropInitialized(BP: 아이콘·메시 교체).
 * - BeginPlay: PopHeight > 0이면 PopDuration 동안 위로 살짝 튀었다 내려오는 연출(물리 없이 보간, 선택 구현).
 */
UCLASS()
class RA_API ALootDropAct : public AActor
{
	GENERATED_BODY()

public:
	ALootDropAct();

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void InitializeDrop(FPrimaryAssetId InItemId, int32 InCount);

	UFUNCTION(BlueprintPure, Category = "Loot")
	FPrimaryAssetId GetItemId() const { return ItemId; }

	UFUNCTION(BlueprintPure, Category = "Loot")
	int32 GetCount() const { return Count; }

protected:
	virtual void BeginPlay() override;

	/** 값이 정해진 뒤 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot")
	void OnDropInitialized();

	UPROPERTY(VisibleAnywhere, Category = "Loot")
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY(VisibleAnywhere, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 획득 범위 반지름(cm, M2-5에서 쓴다) */
	UPROPERTY(EditDefaultsOnly, Category = "Loot", meta = (ClampMin = "0"))
	float PickupRadius = 80.f;

	/** 기본 모습 색 */
	UPROPERTY(EditDefaultsOnly, Category = "Loot")
	FLinearColor DropColor = FLinearColor(0.9f, 0.75f, 0.2f);

	/** 떨어질 때 튀어 오르는 높이(cm). 0이면 연출 없음 */
	UPROPERTY(EditDefaultsOnly, Category = "Loot", meta = (ClampMin = "0"))
	float PopHeight = 40.f;

	UPROPERTY(EditDefaultsOnly, Category = "Loot", meta = (ClampMin = "0.01"))
	float PopDuration = 0.3f;

private:
	FPrimaryAssetId ItemId;
	int32 Count = 0;
};
