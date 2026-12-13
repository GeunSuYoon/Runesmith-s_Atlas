#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProfileRunSubsys.generated.h"

class APawn;
class UWorld;

/**
 * 개발용 자동 프레임 측정(2026-12-13 사용자 요청). Shipping에서는 아무 일도 하지 않는다.
 *
 * 콘솔 RA.ProfileRun(또는 실행 인자 -ExecCmds="RA.ProfileRun")으로 시작하면, 입력 없이 정해진 순서를 실제 시간에 맞춰 돌린다:
 * 거점 대기 → 출정 → 던전 대기 → 점광원 끄고 켜기 → 전투 칸 3곳(적 스폰 → 처치) → 층 이동 4번 → 보스층 → 보스 체력 45%(연출) → 처치 → 귀환 → 거점 대기 → csvprofile stop → 종료.
 * 각 단계 시작에 "PR <단계>" 표시(Insights 북마크·CSV 이벤트)를 남긴다. 측정 중 플레이어는 State.Invincible.
 * 귀환 정산이 저장되므로, 실행마다 저장을 지우는 측정용 패키지에서만 쓴다.
 */
UCLASS()
class RA_API UProfileRunSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** 자동 측정 시작. 이미 진행 중이면 false */
	bool StartProfileRun();

	virtual void Deinitialize() override;

private:
	struct FStep
	{
		float Delay = 0.f;
		FString Name;
		TFunction<void()> Action;
	};

	bool TickRun(float DeltaTime);
	void AddStep(float Delay, const FString& Name, TFunction<void()> Action);

	UWorld* GetCurrentWorld() const;
	APawn* GetPlayerPawn() const;
	void ExecCommand(const FString& Command) const;
	void MakePlayerInvincible() const;
	void MoveToNextCombatCell() const;
	void KillAllEnemies() const;
	void SetBossHealthRatio(float Ratio) const;

	TArray<FStep> Steps;
	int32 StepIndex = INDEX_NONE;
	float StepTime = 0.f;
	FTSTicker::FDelegateHandle TickerHandle;
};
