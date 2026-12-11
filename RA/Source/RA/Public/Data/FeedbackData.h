#pragma once

#include "CoreMinimal.h"
#include "FeedbackData.generated.h"

class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;

/**
 * 타격·시각 피드백 한 묶음 (M3-2). 카메라 셰이크 + 나이아가라 이펙트 + 사운드.
 * 비운 칸은 재생하지 않는다(모두 비면 아무 일도 없다). 재생은 UFeedbackSubsys::PlayFeedback 하나로 모은다.
 * 무기 타·피격 반응·룬 효과 액터·적 공격·적 사망·회피·금 간 벽이 이 구조체 칸을 가진다(데이터에서 에셋을 고른다, 코드에 에셋 이름 없음).
 * 히트 스톱·카메라 줌은 기존 칸(FWeaponComboStep Combo|Impact, UHitReactComp Hit Stop)을 그대로 쓴다.
 */
USTRUCT(BlueprintType)
struct FImpactFeedback
{
	GENERATED_BODY()

	/**
	 * 카메라 셰이크 (CS_ 에셋 = UDefaultCameraShakeBase 자식 BP). 로컬 플레이어 카메라에 건다.
	 * 옵션(UGameOptionSubsys::IsCameraShakeEnabled)이 꺼져 있으면 건너뛴다. 사용자 결정(12-02): 강한 순간에만 넣는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	TSubclassOf<UCameraShakeBase> CameraShake;

	/** 셰이크 세기 배율 (옵션의 셰이크 배율이 다시 곱해진다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake", meta = (ClampMin = "0"))
	float ShakeScale = 1.f;

	/**
	 * 0보다 크면 재생 위치에서 로컬 플레이어 폰까지 거리가 이 값(cm) 이상일 때 셰이크를 건너뛴다(먼 곳의 폭발).
	 * 0이면 거리와 무관하게 건다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake", meta = (ClampMin = "0"))
	float ShakeMaxDistance = 0.f;

	/** 재생 위치에 스폰할 나이아가라 이펙트 (NS_) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Effect")
	TObjectPtr<UNiagaraSystem> Effect;

	/** 이펙트 위치 오프셋 (재생 회전 기준 로컬, cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Effect")
	FVector EffectOffset = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Effect")
	FVector EffectScale = FVector::OneVector;

	/**
	 * 반복 재생(루프) 이펙트를 이 시간(초) 뒤에 끈다. 외부 팩의 횃불·방어막·번개처럼 끝나지 않는 시스템이 남지 않게 한다.
	 * 한 번 터지고 끝나는 이펙트에는 쓰이지 않는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Effect", meta = (ClampMin = "0.05"))
	float LoopingEffectDuration = 1.f;

	/** 재생 위치에서 낼 소리 (SW_·MS_ 등 USoundBase) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Sound")
	TObjectPtr<USoundBase> Sound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Sound", meta = (ClampMin = "0"))
	float VolumeMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Sound", meta = (ClampMin = "0.01"))
	float PitchMultiplier = 1.f;

	/** 비어 있으면(셰이크·이펙트·소리 모두 없음) true */
	bool IsEmpty() const { return !CameraShake && !Effect && !Sound; }
};
