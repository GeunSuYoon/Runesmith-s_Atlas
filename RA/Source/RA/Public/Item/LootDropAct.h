#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "UObject/PrimaryAssetId.h"
#include "LootDropAct.generated.h"

class UStaticMeshComponent;
class USphereComponent;

/**
 * 바닥에 떨어진 부산물 (M2-4, 본문 T015). 적이 죽을 때 AEnemyChar::SpawnDrops가 스폰한다.
 *
 * 동작 계약
 * - 생성자: 루트 PickupSphere(겹침 전용, Pawn과 Overlap, PickupRadius), 그 아래 Mesh(충돌 없음, 엔진 구체 기본, DropColor).
 * - InitializeDrop(ItemId, Count): 값을 저장하고 OnDropInitialized(BP: 아이콘·메시 교체).
 * - BeginPlay: PopHeight > 0이면 PopDuration 동안 위로 살짝 튀었다 내려오는 연출(물리 없이 보간, 선택 구현).
 * 획득 (M2-5, 본문 T019, README 6.1) — E로만 줍는다(2026-11-26 사용자 결정, 밟아도 자동으로 줍지 않는다)
 * - IInteractIntf: PickupSphere 안에서 E(ARAPC가 겹친 IInteractIntf 중 가장 가까운 것). CanInteract = 폰에 UInventoryComp가 있고 Count > 0.
 *   Interact = UInventoryComp::TryPickup(this). 다 들어가면 컴포넌트가 이 액터를 지운다.
 *   배낭이 가득 차면 컴포넌트가 OnPickupBlocked(this)를 보내고(ARAPC가 교체 팝업을 띄운다) 이 액터는 남는다.
 * - SetCount: 일부만 주웠을 때 남은 개수. 0 이하면 지운다.
 */
UCLASS()
class RA_API ALootDropAct : public AActor, public IInteractIntf
{
	GENERATED_BODY()

public:
	ALootDropAct();

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void InitializeDrop(FPrimaryAssetId InItemId, int32 InCount);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetCount(int32 NewCount);

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintPure, Category = "Loot")
	FPrimaryAssetId GetItemId() const { return ItemId; }

	UFUNCTION(BlueprintPure, Category = "Loot")
	int32 GetCount() const { return Count; }

protected:
	/** {Item} {Count} */
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	FText InteractLabelFormat = NSLOCTEXT("Interact", "Loot", "{Item} ×{Count}");

	virtual void BeginPlay() override;

	/** 값이 정해진 뒤 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot")
	void OnDropInitialized();

	UPROPERTY(VisibleAnywhere, Category = "Loot")
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY(VisibleAnywhere, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 획득 범위 반지름(cm) */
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
