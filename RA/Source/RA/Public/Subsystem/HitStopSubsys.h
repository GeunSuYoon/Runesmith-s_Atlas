#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Containers/Ticker.h"
#include "HitStopSubsys.generated.h"

/**
 * 히트 스톱 (M2-4, 본문 T014). 전역 시간 배율(UGameplayStatics::SetGlobalTimeDilation)을 잠깐 낮춘다.
 * 싱글 플레이라 화면 전체가 멈추는 쪽이 피격감이 분명하고, 캐릭터별 CustomTimeDilation은 효과 액터·타이머와 어긋나서 쓰지 않는다.
 *
 * 동작 계약
 * - RequestHitStop(Duration, Dilation): Duration ≤ 0이면 무시. 진행 중이 아니면 지금 전역 배율을 기억하고 Dilation으로 바꾼다.
 *   진행 중이면 배율은 더 낮은 쪽, 끝나는 시각은 더 늦은 쪽으로 합친다.
 *   끝나는 시각은 실제 시간(FPlatformTime::Seconds)으로 재고, FTSTicker로 확인해 기억한 배율로 되돌린다
 *   (월드 타이머는 전역 배율에 같이 느려지므로 쓰지 않는다).
 * - Deinitialize·월드 정리 때 진행 중이면 배율을 되돌리고 티커를 지운다.
 * - 일시정지(SetGamePaused)와는 따로 동작한다.
 */
UCLASS()
class RA_API UHitStopSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Hit Stop")
	void RequestHitStop(float Duration, float TimeDilation);

	UFUNCTION(BlueprintPure, Category = "Hit Stop")
	bool IsHitStopActive() const { return bActive; }

private:
	bool TickHitStop(float DeltaTime);
	void EndHitStop();

	bool bActive = false;
	float SavedTimeDilation = 1.f;
	float ActiveTimeDilation = 1.f;
	double EndRealTime = 0.0;
	FTSTicker::FDelegateHandle TickerHandle;
};
