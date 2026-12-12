#pragma once

#include "CoreMinimal.h"
#include "EnemyAnimSet.generated.h"

class UAnimSequenceBase;

/**
 * 적 한 종의 기본 애니메이션 묶음 (2026-12-11, 외부 에셋 적용).
 * AEnemyChar::AnimSet에 두고 UEnemyAnimInst(애님 BP 없는 C++ 애님 인스턴스)가 읽는다.
 * 대기·이동은 이동 속도로 섞고, 죽으면 사망 애니메이션을 한 번 재생하고 마지막 자세로 멈춘다.
 * 공격·피격 모션은 그대로 공격 GA·UHitReactComp가 MontageSlotName 슬롯에 몽타주로 재생한다.
 * 스켈레톤이 다른 적도 이 데이터만 바꾸면 같은 애님 인스턴스로 움직인다(코드에 에셋 이름 없음).
 */
USTRUCT(BlueprintType)
struct FEnemyAnimSet
{
	GENERATED_BODY()

	/** 멈춰 있을 때 반복 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	/** 움직일 때 반복 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	/** 이동 애니메이션을 1배속으로 재생하는 이동 속도(cm/s). 0이면 늘 1배속 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float MoveAnimSpeed = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.01"))
	float MinMovePlayRate = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.01"))
	float MaxMovePlayRate = 2.f;

	/** 이 속도부터 이동 애니메이션을 섞기 시작한다(cm/s) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float MoveBlendStartSpeed = 10.f;

	/** 이 속도 이상이면 이동 애니메이션만 쓴다(cm/s) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float MoveBlendFullSpeed = 120.f;

	/** 죽을 때 한 번 재생하고 마지막 자세로 멈춘다. 비우면 대기 자세 그대로 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> DeathAnimation;

	/** 사망 애니메이션으로 섞이는 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float DeathBlendTime = 0.15f;

	/**
	 * 애니메이션이 뼈를 수평으로 옮겨도 메시가 캡슐에서 벗어나지 않게 고정한다(2026-12-12).
	 * 루트 모션이 켜지지 않은 외부 애니메이션은 이동을 뼈 위치로 담고 있어, 그대로 두면 메시가
	 * 캡슐 앞으로 달려 나갔다가 반복할 때 되돌아온다. 마지막 자세에서 고정 뼈의 수평 위치를 기준 자세로 되돌린다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|RootLock")
	bool bLockRootTranslation = true;

	/** 고정할 뼈. 비우면 루트 뼈. 루트가 아닌 뼈는 부모 공간 기준으로 고정한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|RootLock", meta = (EditCondition = "bLockRootTranslation"))
	TArray<FName> LockedBones;

	/** 켜면 높이(Z)는 애니메이션 그대로 둔다(튀어 오르는 동작 유지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|RootLock", meta = (EditCondition = "bLockRootTranslation"))
	bool bKeepLockedBoneHeight = true;

	/** 공격·피격 몽타주가 재생되는 슬롯. 공격 GA의 AttackAnimSlot과 같아야 한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	FName MontageSlotName = TEXT("DefaultSlot");
};
