#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Data/DungeonLayout.h"
#include "Data/FeedbackData.h"
#include "Interface/PoolableIntf.h"
#include "CrackedWallAct.generated.h"

class UAbilitySystemComponent;
class UStatAttrSet;
class UStaticMeshComponent;
class UNiagaraComponent;
struct FGameplayEffectSpec;
struct FActiveGameplayEffectHandle;

/**
 * 금 간 벽 (README 2장·5장·7.2). UDungeonDefinitionDA::CrackedWallClass가 가리키는 클래스다.
 * UDungeonSubsys::SpawnLayoutModules가 금 간 벽 경계의 중앙(바닥 높이)에 스폰하고 InitializeEdge로 경계를 넘긴다.
 * 액터의 +X가 북·동쪽 이웃 칸을 향한다. 모듈은 이 경계의 가운데를 비워 두고, 이 액터가 그 틈을 막는다.
 *
 * 부서지는 조건은 벽이 직접 정하지 않는다. ASC를 가진 공격 대상이라 무기 판정에 맞고 룬 훅(ComboFinisherHit)의 대상이 된다.
 * 받은 GE 스펙의 에셋 태그에 BreakEffectTags 중 하나가 있으면 부서진다. (파쇄 룬 데이터가 Effect.CrackedWall.Break를 붙인다)
 * 부서지면 UDungeonSubsys::SetEdge로 그 경계를 Passage로 바꾸고(지도에 통로로 그려진다) 사라진다.
 */
UCLASS(Blueprintable)
class RA_API ACrackedWallAct : public AActor, public IAbilitySystemInterface, public IPoolableIntf
{
	GENERATED_BODY()

public:
	// IPoolableIntf (2026-12-13): 던전 풀에서 다시 쓴다
	virtual void OnPoolAcquired_Implementation() override;

	ACrackedWallAct();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** 스폰 직후 UDungeonSubsys가 부른다. Coord 칸의 Dir 쪽 경계다. */
	void InitializeEdge(FIntPoint InCoord, EDungeonDir InDir);

	/** 벽을 부순다. 경계를 통로로 바꾸고 OnBroken 뒤 사라진다. 두 번 불러도 한 번만 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "CrackedWall")
	void BreakWall();

	UFUNCTION(BlueprintPure, Category = "CrackedWall")
	FIntPoint GetCoord() const { return Coord; }

	UFUNCTION(BlueprintPure, Category = "CrackedWall")
	EDungeonDir GetDir() const { return Dir; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 부서지기 직전에 불린다. 블루프린트에서 파편·소리 등을 더한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "CrackedWall")
	void OnBroken();

	/** 부서질 때 피드백 (M3-2, 본문 T036). OnBroken 직전, 위치·회전 = 벽 */
	UPROPERTY(EditDefaultsOnly, Category = "CrackedWall|Feedback")
	FImpactFeedback BreakFeedback;

	/** 이 태그 중 하나를 에셋 태그로 가진 GE를 받으면 부서진다. 기본값 Effect.CrackedWall.Break */
	UPROPERTY(EditDefaultsOnly, Category = "CrackedWall")
	FGameplayTagContainer BreakEffectTags;

	/** 벽 크기 (X = 두께, Y = 폭, Z = 높이, cm). 모듈의 통로 폭·벽 높이와 맞춘다. */
	UPROPERTY(EditDefaultsOnly, Category = "CrackedWall")
	FVector WallSize = FVector(50.f, 500.f, 600.f);

	/** 메시 머티리얼에 "Color" 벡터 파라미터가 있으면 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "CrackedWall")
	FLinearColor WallColor = FLinearColor(0.8f, 0.35f, 0.1f);

private:
	void OnEffectApplied(UAbilitySystemComponent* SourceASC, const FGameplayEffectSpec& Spec, FActiveGameplayEffectHandle Handle);

	UPROPERTY(VisibleAnywhere, Category = "CrackedWall")
	TObjectPtr<USceneComponent> Root;

	/** 벽 모습 (임시: 엔진 큐브). WallSize로 늘린다. */
	UPROPERTY(VisibleAnywhere, Category = "CrackedWall")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/**
	 * 벽에 붙은 상시 이펙트 (2026-12-03 사용자 요청: 부술 수 있는 벽임을 보인다). 에셋·위치·크기는 BP에서 정한다(비우면 없음).
	 * 무기 타격 이펙트(FWeaponComboStep::HitFeedback)는 진영 없는 대상에 나오지 않는다
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CrackedWall", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraComponent> AmbientEffect;

	UPROPERTY(VisibleAnywhere, Category = "CrackedWall")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComp;

	/** 공용 피해 GE(UStatDamageEC)가 대상 속성을 읽을 수 있게 둔다. 체력은 쓰지 않는다. */
	UPROPERTY()
	TObjectPtr<UStatAttrSet> StatAttrSet;

	UPROPERTY(VisibleInstanceOnly, Category = "CrackedWall")
	FIntPoint Coord = FIntPoint(INDEX_NONE, INDEX_NONE);

	UPROPERTY(VisibleInstanceOnly, Category = "CrackedWall")
	EDungeonDir Dir = EDungeonDir::North;

	bool bEdgeInitialized = false;
	bool bBroken = false;
};
