#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyProjectileAct.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UEnemyProjectileGA;

/**
 * 적 투사체 (M2-4, 본문 T016). UEnemyProjectileGA가 쏜다. BP_Enemy_<이름>_<투사체>로 모습·속도를 정한다.
 *
 * 동작 계약
 * - 생성자: 루트 Collision(구, 반지름 CollisionRadius, Pawn·WorldDynamic과 Overlap, WorldStatic과 Block), Mesh(충돌 없음).
 *   틱으로 직접 움직인다(ProjectileMovement 없이): 매 틱 정면으로 Speed × Delta만큼 sweep 이동(SetActorLocation bSweep).
 * - InitializeProjectile(GA): 어빌리티(약한 참조)와 그 주인(Instigator 액터)을 기억한다. 주인은 판정에서 뺀다.
 * - 겹침/막힘 처리:
 *   · ASC가 있는 액터: GA가 유효하면 GA->HandleProjectileHit(대상). true면 OnProjectileHit(BP) 후 제거(bDestroyOnHit).
 *     false(같은 진영·죽음·이미 맞음)면 그냥 지나간다.
 *   · 이동 sweep이 WorldStatic에 막히면(벽) OnProjectileBlocked(BP) 후 제거.
 * - 날아간 거리가 MaxDistance를 넘으면 제거. 같은 기능을 LifeSpan으로 보조(MaxDistance / Speed + 1초).
 */
UCLASS()
class RA_API AEnemyProjectileAct : public AActor
{
	GENERATED_BODY()

public:
	AEnemyProjectileAct();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void InitializeProjectile(UEnemyProjectileGA* InSourceAbility);

	/** 발사 전에(FinishSpawning 전) 속도·최대 거리를 덮어쓴다. 0 이하 값은 무시 */
	void OverrideFlight(float InSpeed, float InMaxDistance);

	float GetSpeed() const { return Speed; }
	float GetMaxDistance() const { return MaxDistance; }
	float GetCollisionRadius() const { return CollisionRadius; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnCollisionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void OnProjectileHit(AActor* Target);

	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void OnProjectileBlocked(const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 속도(cm/s) */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float Speed = 900.f;

	/** 최대 비행 거리(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float MaxDistance = 1000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float CollisionRadius = 20.f;

	/** 대상에 맞으면 사라진다 */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	bool bDestroyOnHit = true;

private:
	TWeakObjectPtr<UEnemyProjectileGA> SourceAbility;
	float TraveledDistance = 0.f;
};
