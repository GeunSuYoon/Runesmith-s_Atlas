#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "RetargetPoseAnimInst.generated.h"

class URetargetMeshComp;

/**
 * URetargetPoseAnimInst의 프록시.
 * - PreUpdate(게임 스레드): URetargetMeshComp의 초기화 결과와 리더 메시의 컴포넌트 공간 뼈 변환을 복사한다.
 * - Evaluate(작업 스레드): 뼈마다 리더 회전 차이를 기준 자세에 얹고(짝이 없으면 기준 자세), 부모 순서대로 로컬 변환으로 바꾼다.
 */
struct FRetargetPoseAnimInstProxy : public FAnimInstanceProxy
{
	FRetargetPoseAnimInstProxy() = default;
	explicit FRetargetPoseAnimInstProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	bool bValid = false;
	TArray<int32> LeaderIndices;
	TArray<FTransform> LeaderRefCS;
	TArray<FTransform> RefCS;
	TArray<bool> TranslatedFlags;
	TArray<FTransform> LeaderPose;
	float HeightScale = 1.f;
};

/**
 * URetargetMeshComp가 쓰는 애님 인스턴스 (2026-12-12). 애님 BP 없이 리더 메시의 포즈를 스켈레톤이 다른 이 메시로 옮긴다.
 * 컴포넌트가 스스로 지정하므로 BP에서 고를 필요가 없다.
 */
UCLASS(Transient, NotBlueprintable)
class RA_API URetargetPoseAnimInst : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
