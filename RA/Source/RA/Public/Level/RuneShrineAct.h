#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "Interface/PoolableIntf.h"
#include "RuneShrineAct.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URuneChoicePoolDA;
class URuneDefinitionDA;

/**
 * 룬 성소 (M2-1, README 2장 "룬 성소에서 3지선다로 임시 룬"). 발견물이다.
 * 던전 정의의 DiscoveryTable 행(ActorClass = BP_RuneShrineAct)으로 RunSeed가 배치한다.
 *
 * 동작 계약
 * - 생성자: Root, Mesh(엔진 원기둥 등 임시 모습, 충돌은 Pawn을 막는다), InteractSphere(Pawn과 겹침만) 구성.
 * - CanInteract: 아직 쓰지 않았고(!bUsed), 폰이 살아 있고(State.Dead 없음), URuneChoiceSubsys에 진행 중인 요청이 없을 때 true.
 * - Interact: 풀 = OverridePool, 없으면 UDungeonSubsys 현재 던전 정의의 RuneChoicePool.
 *   URuneChoiceSubsys::RequestRuneChoice(폰, 풀, this)가 true면 OnRuneChoiceResolved를 구독한다.
 * - 결과: Source == this일 때만 처리한다. Chosen이 있으면 bUsed = true, 메시 색을 UsedColor로, OnShrineUsed(Chosen) 호출.
 *   (건너뛰기가 없어져 Chosen은 항상 있다. 혹시 nullptr이면 다시 쓸 수 있게 둔다.) 어느 쪽이든 구독을 해제한다.
 * - 색: 메시의 모든 머티리얼 칸의 "Color" 벡터 파라미터에(파라미터가 없는 칸은 그대로) ReadyColor/UsedColor를 넣는다(ADungeonMarkAct와 같은 방식).
 */
UCLASS(Blueprintable)
class RA_API ARuneShrineAct : public AActor, public IInteractIntf, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다
	virtual void OnPoolAcquired_Implementation() override;
	virtual void OnPoolReleased_Implementation() override;

	ARuneShrineAct();

	// IInteractIntf
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintPure, Category = "Rune Shrine")
	bool IsUsed() const { return bUsed; }

	/** 이미 쓴 성소로 되살린다(층을 다시 지을 때 UDungeonSubsys가 부른다). OnShrineUsed는 부르지 않는다 */
	void RestoreUsed();

protected:
	/** 상호작용 안내 문구 */
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	FText InteractLabel = NSLOCTEXT("Interact", "RuneShrine", "룬 성소");

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 룬을 골라 성소를 썼을 때 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune Shrine")
	void OnShrineUsed(URuneDefinitionDA* ChosenRune);

	/** 비우면 현재 던전 정의의 RuneChoicePool을 쓴다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune Shrine")
	TObjectPtr<URuneChoicePoolDA> OverridePool;

	UPROPERTY(EditDefaultsOnly, Category = "Rune Shrine")
	FLinearColor ReadyColor = FLinearColor(0.3f, 0.8f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Rune Shrine")
	FLinearColor UsedColor = FLinearColor(0.25f, 0.25f, 0.25f);

private:
	UFUNCTION()
	void HandleRuneChoiceResolved(UObject* Source, URuneDefinitionDA* Chosen);

	/** 메시 색을 바꾼다. */
	void ApplyColor(const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "Rune Shrine")
	TObjectPtr<USceneComponent> Root;

	/** 모습 (임시: 엔진 원기둥) */
	UPROPERTY(VisibleAnywhere, Category = "Rune Shrine")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 사용 범위. 플레이어 캡슐이 이 구와 겹치면 E로 쓴다. */
	UPROPERTY(VisibleAnywhere, Category = "Rune Shrine")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleInstanceOnly, Category = "Rune Shrine")
	bool bUsed = false;
};
