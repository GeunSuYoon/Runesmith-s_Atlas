#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/DungeonLayout.h"
#include "DungeonModuleAct.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * 격자 한 칸에 배치하는 모듈. UDungeonSubsys가 칸마다 하나씩 스폰하고 BuildModule을 부른다.
 * 기본 구현은 바닥 하나와 네 변의 벽을 큐브 메시로 만든다. 통로·금 간 벽 쪽 변은 가운데를 PassageWidth만큼 비운다.
 * 칸 바닥의 윗면이 액터 위치(Z)에 오고, 액터 위치가 칸 중심이다.
 * 메시가 생기면 이 클래스를 상속한 블루프린트에서 메시·머티리얼·치수를 바꾸거나 OnModuleBuilt에서 장식을 더한다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonModuleAct : public AActor
{
	GENERATED_BODY()

public:
	ADungeonModuleAct();

	/**
	 * 칸 정보로 바닥과 벽을 만든다. 스폰 직후 한 번 부른다.
	 * @param bFillCrackedWalls true면 금 간 벽 쪽 틈을 색이 다른 벽으로 막는다. (금 간 벽 액터가 없을 때)
	 */
	void BuildModule(const FDungeonCell& InCell, float InCellSize, bool bFillCrackedWalls);

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonCell& GetCell() const { return Cell; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	float GetCellSize() const { return CellSize; }

protected:
	/** 기본 바닥·벽을 만든 뒤 불린다. 블루프린트에서 장식·조명 등을 더한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon")
	void OnModuleBuilt();

	/** 바닥 메시. 크기 100cm 큐브 기준으로 늘린다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Mesh")
	TObjectPtr<UStaticMesh> FloorMesh;

	/** 벽 메시. 크기 100cm 큐브 기준으로 늘린다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Mesh")
	TObjectPtr<UStaticMesh> WallMesh;

	/** 바닥·벽 머티리얼. "Color" 벡터 파라미터가 있으면 아래 색을 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Mesh")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	/** 칸 역할별 바닥 색 (임시 구분용) */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Color")
	TMap<EDungeonCellRole, FLinearColor> FloorColors;

	UPROPERTY(EditDefaultsOnly, Category = "Module|Color")
	FLinearColor WallColor = FLinearColor(0.25f, 0.22f, 0.2f);

	/** 금 간 벽 액터가 없을 때 틈을 막는 벽의 색 */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Color")
	FLinearColor CrackedWallColor = FLinearColor(0.8f, 0.35f, 0.1f);

	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "0"))
	float FloorThickness = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "0"))
	float WallHeight = 250.f;

	/** 벽 두께. 이웃 칸도 같은 변에 벽을 세우므로 실제 벽은 이 값의 두 배가 된다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "1"))
	float WallThickness = 25.f;

	/** 통로 폭 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "0"))
	float PassageWidth = 500.f;

private:
	UStaticMeshComponent* AddBox(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color);
	void BuildSide(EDungeonDir Dir, bool bFillCrackedWalls);

	UPROPERTY(VisibleAnywhere, Category = "Dungeon")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleInstanceOnly, Category = "Dungeon")
	FDungeonCell Cell;

	UPROPERTY(VisibleInstanceOnly, Category = "Dungeon")
	float CellSize = 0.f;
};
