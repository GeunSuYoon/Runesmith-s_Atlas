#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LoadingScreenSubsys.generated.h"

class UUserWidget;
class UWorld;

DECLARE_MULTICAST_DELEGATE(FOnLoadingScreenFinished);

/**
 * 로딩 화면 (2026-12-13 사용자 결정): 거점 → 던전, 던전 층 이동, 던전 → 거점 때 화면을 덮고 입력을 잠근다.
 *
 * 흐름: BeginLoading(일) → 로딩 위젯(UExpeditionDS::LoadingScreenClass)을 띄워 LoadingFadeInTime 동안 덮는다 →
 * 다 덮이고 그 화면이 LoadingCoverFrames 프레임 그려진 뒤 일을 한 번 실행한다(맵 열기·층 짓기) →
 * 맵을 옮겼으면 새 맵이 열린 뒤 위젯을 다시 띄운다 → 일이 끝난 뒤(또는 새 맵이 열린 뒤) LoadingMinDuration이 지나면
 * 입력을 풀고(IsInputBlocked = false) LoadingFadeOutTime 동안 걷는다.
 * 던전 생성·풀 웜업은 던전 레벨 BeginPlay에서 한 번에 끝나므로 따로 기다리지 않는다.
 * 위젯 클래스가 비어 있으면 화면 없이 일을 바로 실행한다.
 */
UCLASS()
class RA_API ULoadingScreenSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** 화면을 덮은 뒤 Work를 실행한다. 이미 로딩 중이면 false(Work는 실행하지 않는다) */
	bool BeginLoading(TFunction<void()> Work);

	/** 덮기 시작부터 걷기 시작 전까지 true. ARAPC가 이 동안 입력을 무시한다 */
	bool IsInputBlocked() const;

	/** 로딩 화면이 떠 있는지(걷는 중 포함) */
	bool IsLoading() const { return Phase != EPhase::Idle; }

	static bool IsInputBlocked(const UObject* WorldContext);

	FOnLoadingScreenFinished OnLoadingFinished;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	enum class EPhase : uint8
	{
		Idle,
		FadingIn,
		Holding,
		FadingOut,
	};

	bool Tick(float DeltaTime);
	void ShowWidget();
	void RemoveWidget();
	void SetOpacity(float Opacity);
	void HandlePreLoadMap(const FString& MapName);
	void HandlePostLoadMap(UWorld* LoadedWorld);

	EPhase Phase = EPhase::Idle;
	TFunction<void()> PendingWork;
	float PhaseTime = 0.f;
	int32 CoveredFrames = 0;
	bool bMapLoading = false;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Widget;

	FTSTicker::FDelegateHandle TickerHandle;
	FDelegateHandle PreLoadMapHandle;
	FDelegateHandle PostLoadMapHandle;
};
