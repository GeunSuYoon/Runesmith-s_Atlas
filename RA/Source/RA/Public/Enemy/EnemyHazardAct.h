#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GAS/Ability/EnemyAttackGA.h"
#include "EnemyHazardAct.generated.h"

class UAbilitySystemComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * 적이 까는 바닥 장판 (M3-1, 본문 T033). UEnemyHazardGA가 스폰한다. BP_Enemy_<이름>_<장판>으로 모습·크기·수명을 정한다.
 * 거대 거미의 거미집 = 밟고 있는 동안 감속 GE를 주기적으로 거는 장판.
 *
 * 동작 계약
 * - 생성자: 루트 Area(구, 반지름 Radius, Pawn과만 Overlap, 나머지 무시), Mesh(충돌 없음, 바닥 표시용. BP에서 엔진 Plane + 머티리얼).
 *   틱은 쓰지 않는다(주기는 타이머).
 * - InitializeHazard(주인 ASC, 효과, 수명 덮어쓰기): FinishSpawning 전에 부른다. 주인 ASC(약한 참조)·효과 목록을 기억하고,
 *   수명 덮어쓰기 > 0이면 LifeSpan 대신 그 값을 쓴다.
 * - BeginPlay: Area 반지름 = Radius, Mesh 크기 = (Radius × 2 / MeshBaseSize)로 X·Y 배율(Z는 그대로). SetLifeSpan(수명).
 *   OnHazardStarted(BP). 곧바로 한 번 Pulse하고 PulseInterval(> 0)마다 반복한다.
 * - Pulse: Area와 겹친 액터마다 IsValidHazardTarget이면 효과를 건다: 주인 ASC로 MakeOutgoingSpec(Effect, 레벨 1, 컨텍스트 Instigator = 주인 아바타)
 *   → SetByCallerMagnitudes를 SetSetByCallerMagnitude → ApplyGameplayEffectSpecToTarget(대상 ASC). 건 대상마다 OnHazardApplied(BP, 대상).
 *   주인 ASC가 없어졌으면(주인 사망·제거) 효과를 걸지 않고 표시만 남는다.
 * - IsValidHazardTarget: ASC가 있고 RACombat::IsValidAttackTarget(주인 아바타, 대상)(같은 진영·죽은 대상·주인 제외).
 * - 감속처럼 시간이 있는 효과는 SetByCaller.Duration을 PulseInterval보다 조금 길게 두면 밟고 있는 동안 유지되고 벗어나면 곧 풀린다(데이터).
 */
UCLASS()
class RA_API AEnemyHazardAct : public AActor
{
	GENERATED_BODY()

public:
	AEnemyHazardAct();

	UFUNCTION(BlueprintCallable, Category = "Hazard")
	void InitializeHazard(UAbilitySystemComponent* InOwnerASC, const TArray<FEnemyAttackEffect>& InEffects, float InLifeSpanOverride);

	float GetRadius() const { return Radius; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 겹친 대상에 효과를 건다 */
	void Pulse();

	bool IsValidHazardTarget(AActor* Target) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Hazard")
	void OnHazardStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Hazard")
	void OnHazardApplied(AActor* Target);

	UPROPERTY(VisibleAnywhere, Category = "Hazard")
	TObjectPtr<USphereComponent> Area;

	UPROPERTY(VisibleAnywhere, Category = "Hazard")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 장판 반지름(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard", meta = (ClampMin = "1"))
	float Radius = 200.f;

	/** 수명(초). InitializeHazard의 덮어쓰기가 있으면 그 값 */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard", meta = (ClampMin = "0"))
	float LifeSpan = 8.f;

	/** 효과를 거는 주기(초). 0이면 처음 한 번만 */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard", meta = (ClampMin = "0"))
	float PulseInterval = 0.5f;

	/** Mesh의 원래 한 변 길이(cm). 엔진 Plane은 100 */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard", meta = (ClampMin = "1"))
	float MeshBaseSize = 100.f;

	/** InitializeHazard를 거치지 않고 레벨에 놓았을 때 쓸 효과 (보통 비운다. GA의 TargetEffects가 들어온다) */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard")
	TArray<FEnemyAttackEffect> Effects;

private:
	TWeakObjectPtr<UAbilitySystemComponent> OwnerASC;
	float LifeSpanOverride = 0.f;
	FTimerHandle PulseTimer;
};
