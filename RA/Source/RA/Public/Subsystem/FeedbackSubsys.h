#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/FeedbackData.h"
#include "FeedbackSubsys.generated.h"

class UCameraShakeBase;

/**
 * 타격·시각 피드백 재생 (M3-2, 본문 T036). FImpactFeedback 하나를 한 곳에서 재생한다.
 *
 * 동작 계약
 * - PlayFeedback(Feedback, Location, Rotation):
 *   1) Effect가 있으면 UNiagaraFunctionLibrary::SpawnSystemAtLocation(월드, Effect, Location + Rotation.RotateVector(EffectOffset), Rotation, EffectScale).
 *   2) Sound가 있으면 UGameplayStatics::PlaySoundAtLocation(월드, Sound, Location, Rotation, VolumeMultiplier, PitchMultiplier).
 *   3) CameraShake가 있으면 PlayCameraShake(CameraShake, ShakeScale, Location, ShakeMaxDistance).
 *   Feedback.IsEmpty()면 아무것도 하지 않는다. 월드가 게임 월드가 아니면(에디터 미리보기) 아무것도 하지 않는다.
 * - PlayCameraShake(ShakeClass, Scale, Location, MaxDistance):
 *   UGameOptionSubsys::IsCameraShakeEnabled()가 false거나 ShakeClass·Scale ≤ 0이면 건너뛴다.
 *   MaxDistance > 0이고 첫 로컬 PC의 폰과 Location의 거리가 MaxDistance 이상이면 건너뛴다.
 *   첫 로컬 PC의 PlayerCameraManager->StartCameraShake(ShakeClass, Scale × UGameOptionSubsys::GetCameraShakeScale()).
 * - 히트 스톱은 이 클래스가 하지 않는다(UHitStopSubsys). 연출(UCinematicSubsys) 중에도 재생한다.
 */
UCLASS()
class RA_API UFeedbackSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Feedback")
	void PlayFeedback(const FImpactFeedback& Feedback, FVector Location, FRotator Rotation);

	UFUNCTION(BlueprintCallable, Category = "Feedback")
	void PlayCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale, FVector Location, float MaxDistance);

	/** 월드 컨텍스트에서 찾아 재생한다(없으면 아무것도 하지 않는다). 피드백 칸을 가진 클래스가 이 함수를 부른다 */
	static void Play(const UObject* WorldContext, const FImpactFeedback& Feedback, const FVector& Location, const FRotator& Rotation);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
