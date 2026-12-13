#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "Interface/PoolableIntf.h"
#include "DungeonMarkAct.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * 던전 표식(경계석, 버려진 광차 등) 기반 액터. FDungeonMarkRow::ActorClass가 가리키는 클래스다.
 * UDungeonSubsys가 MapSeed로 정한 칸에 스폰하고 InitializeMark로 칸과 표식 행을 넘긴다.
 * 플레이어가 InteractSphere 안에서 조사 키(E)를 누르면 UDungeonSubsys::SurveyMark로 조사 완료를 기록한다.
 * 기본 모습은 엔진 원기둥이다. 표식별 메시는 이 클래스를 상속한 블루프린트에서 바꾸고, 표식 행의 ActorClass에 넣는다.
 */
UCLASS(Blueprintable)
class RA_API ADungeonMarkAct : public AActor, public IInteractIntf, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다

	ADungeonMarkAct();

	/** 스폰 직후 UDungeonSubsys가 부른다. */
	void InitializeMark(FIntPoint InCoord, FName InMarkRowName);

	UFUNCTION(BlueprintPure, Category = "Mark")
	FIntPoint GetCoord() const { return Coord; }

	UFUNCTION(BlueprintPure, Category = "Mark")
	FName GetMarkRowName() const { return MarkRowName; }

	UFUNCTION(BlueprintPure, Category = "Mark")
	bool IsSurveyed() const { return bSurveyed; }

	/** 표식 행의 DisplayName. 행을 찾지 못하면 행 이름 */
	UFUNCTION(BlueprintPure, Category = "Mark")
	FText GetMarkDisplayName() const;

	// IInteractIntf
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

protected:
	virtual void BeginPlay() override;

	/** 조사를 마친 뒤 불린다. 블루프린트에서 연출을 더한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Mark")
	void OnSurveyed();

	/** 표식 색. 메시 머티리얼에 "Color" 벡터 파라미터가 있으면 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Mark")
	FLinearColor UnsurveyedColor = FLinearColor(0.9f, 0.75f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "Mark")
	FLinearColor SurveyedColor = FLinearColor(0.2f, 0.6f, 0.7f);

private:
	void ApplyColor();

	UPROPERTY(VisibleAnywhere, Category = "Mark")
	TObjectPtr<USceneComponent> Root;

	/** 표식 모습 (임시: 엔진 원기둥) */
	UPROPERTY(VisibleAnywhere, Category = "Mark")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 조사 범위. 플레이어 캡슐이 이 구와 겹치면 E로 조사할 수 있다. 반지름은 블루프린트 기본값에서 바꾼다. */
	UPROPERTY(VisibleAnywhere, Category = "Mark")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MeshMaterial;

	UPROPERTY(VisibleInstanceOnly, Category = "Mark")
	FIntPoint Coord = FIntPoint(INDEX_NONE, INDEX_NONE);

	UPROPERTY(VisibleInstanceOnly, Category = "Mark")
	FName MarkRowName;

	UPROPERTY(VisibleInstanceOnly, Category = "Mark")
	bool bSurveyed = false;
};
