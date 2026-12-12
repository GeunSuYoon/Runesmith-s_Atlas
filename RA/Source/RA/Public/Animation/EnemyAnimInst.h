#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Data/EnemyAnimSet.h"
#include "EnemyAnimInst.generated.h"

/**
 * UEnemyAnimInst의 프록시. 애님 그래프 없이 네이티브 코드로 포즈를 만든다.
 * - PreUpdate(게임 스레드): 주인 AEnemyChar의 AnimSet·수평 속도·사망 여부를 복사한다.
 * - Update(작업 스레드): 몽타주 슬롯을 등록·가중치 갱신하고, 대기·이동·사망 재생 시간과 섞는 비율을 진행한다.
 * - Evaluate(작업 스레드): 대기 ↔ 이동(속도 비율) → 사망 섞기 → 슬롯(몽타주) 순서로 포즈를 만든다(엔진 FAnimNode_Slot과 같은 방식).
 */
struct FEnemyAnimInstProxy : public FAnimInstanceProxy
{
	FEnemyAnimInstProxy() = default;
	explicit FEnemyAnimInstProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	FEnemyAnimSet AnimSet;
	float Speed = 0.f;
	bool bDead = false;

	double IdleTime = 0.0;
	double MoveTime = 0.0;
	double DeathTime = 0.0;
	float MoveWeight = 0.f;
	float DeathWeight = 0.f;

	FGraphTraversalCounter SlotInitCounter;
	float SlotNodeWeight = 0.f;
	float SourceWeight = 1.f;
	float TotalNodeWeight = 0.f;
};

/**
 * 애님 BP 없이 쓰는 적 공용 애님 인스턴스 (2026-12-11, 외부 에셋 적용).
 * 애니메이션은 AEnemyChar::AnimSet(FEnemyAnimSet)에 지정한다. AnimSet에 대기 애니메이션이 있으면 AEnemyChar가 BeginPlay에서
 * 메시의 애님 클래스를 이 클래스로 바꾼다(BP에서 Anim Class를 따로 고를 필요 없음).
 * 스켈레톤과 상관없이 동작한다. 죽는 순간 재생 중인 몽타주를 멈춘다.
 */
UCLASS()
class RA_API UEnemyAnimInst : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	bool bWasDead = false;
};
