#pragma once

#include "CoreMinimal.h"
#include "Data/FeedbackData.h"
#include "CinematicData.generated.h"

class ULevelSequence;
class UAnimSequenceBase;

/**
 * 체력 비율 연출 하나 (M3-2, 사용자 요청 12-02: 거대 거미 체력 절반 이하 → 방 가운데로 뛰어 옮긴 뒤 포효).
 * AEnemyChar::HealthCinematics에 넣는다. 코드에 적 이름이 없고, 어느 적이든 데이터만 넣으면 같은 연출을 한다.
 * 재생은 UCinematicSubsys::PlayEnemyCinematic. 흐름: 전투 정지 → 칸 가운데로 도약 → 포효(애니메이션·피드백) + 레벨 시퀀스 → 전투 재개.
 */
USTRUCT(BlueprintType)
struct FEnemyHealthCinematic
{
	GENERATED_BODY()

	/** 체력 / 최대 체력이 이 값 이하로 처음 내려가면 한 번 재생한다 (살아 있을 때만) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthRatio = 0.5f;

	/**
	 * 재생할 레벨 시퀀스 (LS_). 비우면 카메라 컷 없이 HoldDuration 동안 정지만 한다.
	 * 시퀀스는 칸 가운데(도약 도착점)를 원점으로, 적이 바라보는 방향을 +X로 만든다(인스턴스 데이터 TransformOrigin).
	 * 카메라는 스폰 가능한 Cine Camera + Camera Cut 트랙으로 둔다. 적은 바인딩 태그 ActorBindingTag로 런타임에 묶인다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic")
	TSoftObjectPtr<ULevelSequence> Sequence;

	/** 시퀀스의 이 바인딩 태그에 이 적을 묶는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic")
	FName ActorBindingTag = TEXT("Boss");

	/** 시퀀스의 이 바인딩 태그에 플레이어 폰을 묶는다 (시퀀스에 태그가 없으면 무시) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic")
	FName PlayerBindingTag = TEXT("Player");

	/** 시퀀스가 없을 때 정지해 있을 시간(초, 도약 뒤) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0"))
	float HoldDuration = 2.f;

	// ---- 도약 ----

	/** 켜면 전투를 멈춘 뒤 지금 칸(던전 격자)의 가운데로 뛰어 옮긴다. 던전이 없으면 제자리 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Leap")
	bool bLeapToCellCenter = true;

	/** 도약 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Leap", meta = (ClampMin = "0.01"))
	float LeapDuration = 0.6f;

	/** 도약 포물선 최고 높이(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Leap", meta = (ClampMin = "0"))
	float LeapHeight = 300.f;

	/** 착지할 때 피드백 (쿵: 셰이크·먼지·소리) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Leap")
	FImpactFeedback LandFeedback;

	// ---- 포효 (착지 뒤, 시퀀스와 함께 시작) ----

	/** 적에게 재생할 포효 애니메이션 (시퀀스 또는 몽타주의 애니메이션). 비우면 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Roar")
	TObjectPtr<UAnimSequenceBase> RoarAnimation;

	/** 포효 애니메이션 슬롯 (시퀀스일 때 동적 몽타주 슬롯) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Roar")
	FName RoarAnimSlot = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Roar", meta = (ClampMin = "0.01"))
	float RoarAnimPlayRate = 1.f;

	/** 착지 뒤 포효 피드백까지의 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Roar", meta = (ClampMin = "0"))
	float RoarFeedbackDelay = 0.3f;

	/** 포효 피드백 (큰 셰이크·포효 소리) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cinematic|Roar")
	FImpactFeedback RoarFeedback;
};
