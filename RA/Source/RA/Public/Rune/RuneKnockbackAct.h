#pragma once

#include "CoreMinimal.h"
#include "Rune/RuneEffectAct.h"
#include "RuneKnockbackAct.generated.h"

class ACharacter;

/**
 * 대상 하나를 밀어내는 효과 (M2-1). 예: 돌풍 1중첩 3타 넉백, 2중첩 적끼리 충돌 연쇄, 3중첩 거리 증가·벽 충돌 피해 2배.
 * Context.TargetActor(ACharacter)를 민다. 대상이 캐릭터가 아니거나 IsValidEffectTarget을 통과하지 못하면 바로 사라진다.
 *
 * 동작 계약
 * 1. BeginPlay: 밀 방향 = 액터 정면(놓는 쪽이 주인 → 대상 방향으로 놓는다)의 수평 성분. 거리 Distance, 시간 Duration(레벨 = 중첩).
 *    대상 ASC에 Status.Knockback 루스 태그를 붙이고 액터를 대상에 붙인다(AttachToActor). 대상 이동 컴포넌트의 입력 이동은 막지 않는다.
 * 2. Tick: 대상 캡슐을 남은 거리만큼 일정 속도로 sweep 이동(SetActorLocation bSweep)한다.
 * 3. sweep이 막혔을 때
 *    - 막은 것이 IsValidEffectTarget을 통과한 캐릭터(다른 적)이고 Context.ChainDepth < MaxChainDepth(레벨 = 중첩)면:
 *      PawnHitEffect를 밀리던 대상과 부딪힌 대상 둘 다에 적용하고, 부딪힌 대상에게 같은 클래스의 넉백을 새로 놓는다
 *      (ChainDepth + 1, AffectedActors에 두 대상 추가, 방향 = 이 넉백 방향). 이미 AffectedActors에 있는 대상은 다시 밀지 않는다.
 *    - 막은 것이 캐릭터인데 위 조건이 아니면(깊이 초과, 이미 맞은 대상, 대상 조건 불일치) 효과 없이 멈춘다.
 *    - 그 밖의 막힘(벽 등 WorldStatic)이면 WallHitEffect를 밀리던 대상에 적용한다. SetByCaller.DamageMultiplier에
 *      WallHitDamageMultiplier(레벨 = 중첩)를 곱해 넘긴다(Context 값이 없으면 그 값 그대로).
 *    어느 경우든 이 넉백은 그 자리에서 끝난다.
 * 4. 끝날 때(거리 소진, 막힘, 시간 초과, 대상 사망) Status.Knockback을 떼고 사라진다.
 */
UCLASS(abstract, Blueprintable)
class RA_API ARuneKnockbackAct : public ARuneEffectAct
{
	GENERATED_BODY()

public:
	ARuneKnockbackAct();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 막혔을 때 처리 (계약 3) */
	void HandleBlocked(const FHitResult& Hit);

	/** 넉백을 끝낸다 (계약 4) */
	void FinishKnockback();

	/** 부딪힌 캐릭터에 같은 넉백을 이어서 놓을 때 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnKnockbackChained(AActor* HitActor);

	/** 벽에 부딪혔을 때 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnKnockbackHitWall(const FVector& ImpactPoint);

	/** 밀어내는 거리 (cm). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	FScalableFloat Distance;

	/** 밀어내는 시간 (초). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	FScalableFloat Duration;

	/** 다른 적과 부딪혀 연쇄할 수 있는 최대 깊이. 0이면 연쇄하지 않는다(1중첩). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	FScalableFloat MaxChainDepth;

	/** 적끼리 부딪혔을 때 두 대상에 적용할 GE. 비우면 피해 없이 연쇄만 한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	TSubclassOf<UGameplayEffect> PawnHitEffect;

	/** 벽에 부딪혔을 때 밀리던 대상에 적용할 GE. 비우면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	TSubclassOf<UGameplayEffect> WallHitEffect;

	/** 벽 충돌 피해 배율 (3중첩 2배). 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Knockback")
	FScalableFloat WallHitDamageMultiplier;

	/** 밀리는 캐릭터 */
	UPROPERTY(Transient)
	TWeakObjectPtr<ACharacter> PushedCharacter;

	FVector PushDirection = FVector::ZeroVector;
	float RemainingDistance = 0.f;
	float PushSpeed = 0.f;
	float ElapsedTime = 0.f;
	float TotalDuration = 0.f;
	bool bFinished = false;
};
