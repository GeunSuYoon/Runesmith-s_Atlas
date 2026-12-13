#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/DungeonLayout.h"
#include "Interface/PoolableIntf.h"
#include "DungeonModuleAct.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;
class UNiagaraSystem;
class UNiagaraComponent;
class UPointLightComponent;

/** 칸 장식을 놓을 자리 */
UENUM(BlueprintType)
enum class EDungeonPropPlacement : uint8
{
	/** 막힌 벽(Wall 변)의 안쪽 면. 벽을 등지고 칸 안쪽을 본다. */
	WallSide,
	/** 네 모서리 중 하나 */
	Corner,
	/** 바닥 가장자리 띠(칸 중심의 적·표식 자리를 피한다) */
	FloorEdge,
	/** 칸 가운데 (Offset만 더한다). 천장 등 */
	Center,
};

/**
 * 칸 하나에 놓는 장식 한 종류 (메시·이펙트·조명). 칸 좌표로 정한 난수라 같은 칸은 늘 같은 모양이다(지형 시드와 무관, 보기 전용).
 * 충돌은 없다(적 이동·내비게이션·전투 판정에 영향을 주지 않는다).
 */
USTRUCT(BlueprintType)
struct FDungeonModuleProp
{
	GENERATED_BODY()

	/** 비워도 된다(이펙트·조명만 놓을 때) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UStaticMesh> Mesh;

	/** 붙여 두는 나이아가라 이펙트(횃불 불꽃 등, 반복 재생 가능) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UNiagaraSystem> Effect;

	/** 이펙트 위치 (장식 기준 로컬, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FVector EffectOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FVector EffectScale = FVector::OneVector;

	/** 0보다 크면 점광원을 붙인다(그림자 없음) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Light", meta = (ClampMin = "0"))
	float LightIntensity = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Light", meta = (ClampMin = "0"))
	float LightRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Light")
	FLinearColor LightColor = FLinearColor(1.f, 0.6f, 0.3f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Light")
	FVector LightOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement")
	EDungeonPropPlacement Placement = EDungeonPropPlacement::WallSide;

	/** 이 종류를 놓을 확률 (칸마다 한 번 판정) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement", meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement", meta = (ClampMin = "0"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement", meta = (ClampMin = "0"))
	int32 MaxCount = 1;

	/** 자리 기준 로컬 오프셋. WallSide면 X = 벽에서 안쪽으로, Z = 높이 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement")
	FVector Offset = FVector::ZeroVector;

	/** 장식 기본 회전 (자리 방향 위에 더한다) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement")
	FRotator Rotation = FRotator::ZeroRotator;

	/** 켜면 Yaw를 무작위로 더 돌린다 (FloorEdge·Corner용) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement")
	bool bRandomYaw = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement", meta = (ClampMin = "0.01"))
	float ScaleMin = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement", meta = (ClampMin = "0.01"))
	float ScaleMax = 1.f;

	/** 비우면 모든 칸, 채우면 이 역할의 칸에만 놓는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop|Placement")
	TArray<EDungeonCellRole> Roles;
};

/**
 * 격자 한 칸에 배치하는 모듈. UDungeonSubsys가 칸마다 하나씩 스폰하고 BuildModule을 부른다.
 * 기본 구현은 바닥 하나와 네 변의 벽을 큐브 메시로 만든다. 통로·금 간 벽 쪽 변은 가운데를 PassageWidth만큼 비운다.
 * 칸 바닥의 윗면이 액터 위치(Z)에 오고, 액터 위치가 칸 중심이다.
 * 메시가 생기면 이 클래스를 상속한 블루프린트에서 메시·머티리얼·치수를 바꾸거나 OnModuleBuilt에서 장식을 더한다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonModuleAct : public AActor, public IPoolableIntf
{
	GENERATED_BODY()

public:
	ADungeonModuleAct();

	/**
	 * 칸 정보로 바닥과 벽을 만든다. 스폰 직후 한 번 부른다.
	 * @param bFillCrackedWalls true면 금 간 벽 쪽 틈을 색이 다른 벽으로 막는다. (금 간 벽 액터가 없을 때)
	 */
	void BuildModule(const FDungeonCell& InCell, float InCellSize, bool bFillCrackedWalls);

	// IPoolableIntf (2026-12-13): 칸 모듈은 풀에서 다시 쓴다. 바닥·벽·장식 컴포넌트도 지우지 않고 다시 쓴다(BuildModule이 필요한 만큼 꺼내고 남는 것은 숨긴다).
	virtual void OnPoolWarmup_Implementation() override;
	virtual void OnPoolReleased_Implementation() override;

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

	/**
	 * 채우면 바닥에 이 머티리얼을 그대로 쓴다(색 파라미터를 넣지 않는다). 큐브를 크게 늘리므로 월드 좌표로 타일링하는
	 * 머티리얼(M_Dungeon_WorldTiled 계열)을 넣는다. 비우면 BaseMaterial + 역할 색.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Mesh")
	TObjectPtr<UMaterialInterface> FloorMaterial;

	/** 채우면 벽(금 간 벽 틈 메움 제외)에 이 머티리얼을 그대로 쓴다. 비우면 BaseMaterial + WallColor */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Mesh")
	TObjectPtr<UMaterialInterface> WallMaterial;

	/** 칸마다 놓는 장식(버팀목·조명·광석 등). 칸 좌표 난수로 놓는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Props")
	TArray<FDungeonModuleProp> Props;

	/** 장식 난수에 섞는 값. 같은 모듈 BP를 다른 던전에 쓸 때 배치를 바꾸고 싶으면 바꾼다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Props")
	int32 PropSeedSalt = 0;

	/** WallSide 장식을 벽 가운데에서 이 비율(반 길이 기준)까지 옆으로 흩는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Props", meta = (ClampMin = "0", ClampMax = "1"))
	float WallPropSpread = 0.6f;

	/** FloorEdge·Corner 장식을 벽에서 이만큼(cm) 떨어뜨린다 */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Props", meta = (ClampMin = "0"))
	float PropEdgeInset = 150.f;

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
	float WallHeight = 600.f;

	/** 켜면 벽 위에 칸 전체를 덮는 천장을 만든다 (2026-12-13, 던전 조명) */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Ceiling")
	bool bBuildCeiling = false;

	/** 비우면 WallMaterial(없으면 BaseMaterial + WallColor) */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Ceiling")
	TObjectPtr<UMaterialInterface> CeilingMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Module|Ceiling", meta = (ClampMin = "1"))
	float CeilingThickness = 20.f;

	/** 끄면 천장이 그림자를 만들지 않아 레벨의 해·하늘 빛이 천장을 지나 바닥까지 들어온다 */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Ceiling")
	bool bCeilingCastShadow = false;

	/** 벽 두께. 이웃 칸도 같은 변에 벽을 세우므로 실제 벽은 이 값의 두 배가 된다. */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "1"))
	float WallThickness = 25.f;

	/** 통로 폭 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Module|Size", meta = (ClampMin = "0"))
	float PassageWidth = 500.f;

private:
	UStaticMeshComponent* AddBox(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color, UMaterialInterface* OverrideMaterial = nullptr);
	void BuildSide(EDungeonDir Dir, bool bFillCrackedWalls);
	void BuildProps();
	void SpawnProp(const FDungeonModuleProp& Prop, const FVector& Location, const FRotator& Rotation, float Scale);

	/** 컴포넌트 다시 쓰기: 이번 빌드에서 쓴 개수를 0으로 되돌린다 / 쓰지 않은 컴포넌트를 숨긴다 */
	void BeginReuse();
	void HideUnusedComponents();
	UStaticMeshComponent* TakeMeshComponent(TArray<TObjectPtr<UStaticMeshComponent>>& Pool, int32& Used);
	UNiagaraComponent* TakeEffectComponent();
	UPointLightComponent* TakeLightComponent();
	void BuildCellContents(bool bFillCrackedWalls, bool bWarmupAllProps);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BoxComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PropMeshComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> EffectComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> LightComponents;

	int32 UsedBoxes = 0;
	int32 UsedPropMeshes = 0;
	int32 UsedEffects = 0;
	int32 UsedLights = 0;

	/** 웜업 빌드: 확률·역할을 무시하고 장식마다 최대 개수를 놓는다 */
	bool bWarmupAllProps = false;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleInstanceOnly, Category = "Dungeon")
	FDungeonCell Cell;

	UPROPERTY(VisibleInstanceOnly, Category = "Dungeon")
	float CellSize = 0.f;
};
