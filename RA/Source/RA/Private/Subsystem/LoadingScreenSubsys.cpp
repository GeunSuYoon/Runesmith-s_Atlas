#include "Subsystem/LoadingScreenSubsys.h"
#include "Framework/RAProfiling.h"

#include "Blueprint/UserWidget.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystem/ObjectPoolSubsys.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogLoadingScreen, Log, All);

namespace
{
	constexpr int32 LoadingScreenZOrder = 1000;
}

void ULoadingScreenSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &ULoadingScreenSubsys::HandlePreLoadMap);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULoadingScreenSubsys::HandlePostLoadMap);
}

void ULoadingScreenSubsys::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
	TickerHandle.Reset();
	Super::Deinitialize();
}

bool ULoadingScreenSubsys::BeginLoading(TFunction<void()> Work)
{
	if (Phase == EPhase::FadingIn || Phase == EPhase::Holding)
	{
		return false;
	}

	const UExpeditionDS* Settings = GetDefault<UExpeditionDS>();
	if (Settings->LoadingScreenClass.IsNull())
	{
		if (Work)
		{
			Work();
		}
		return true;
	}

	RA_PROFILE_MARK(TEXT("RA LoadingBegin"));
	PendingWork = MoveTemp(Work);
	// 걷는 중에 다시 덮으면 지금 불투명도에서 이어서 덮는다.
	PhaseTime = Phase == EPhase::FadingOut && Settings->LoadingFadeOutTime > 0.f && Settings->LoadingFadeInTime > 0.f
		? (1.f - FMath::Clamp(PhaseTime / Settings->LoadingFadeOutTime, 0.f, 1.f)) * Settings->LoadingFadeInTime
		: 0.f;
	Phase = EPhase::FadingIn;
	CoveredFrames = 0;
	ShowWidget();
	SetOpacity(Settings->LoadingFadeInTime > 0.f ? PhaseTime / Settings->LoadingFadeInTime : 1.f);

	if (!TickerHandle.IsValid())
	{
		TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULoadingScreenSubsys::Tick));
	}
	return true;
}

bool ULoadingScreenSubsys::IsInputBlocked() const
{
	return Phase == EPhase::FadingIn || Phase == EPhase::Holding;
}

bool ULoadingScreenSubsys::IsInputBlocked(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const ULoadingScreenSubsys* Subsys = GameInstance ? GameInstance->GetSubsystem<ULoadingScreenSubsys>() : nullptr;
	return Subsys && Subsys->IsInputBlocked();
}

bool ULoadingScreenSubsys::Tick(float DeltaTime)
{
	const UExpeditionDS* Settings = GetDefault<UExpeditionDS>();
	if (bMapLoading)
	{
		return true;
	}
	PhaseTime += DeltaTime;

	switch (Phase)
	{
	case EPhase::FadingIn:
	{
		const float Alpha = Settings->LoadingFadeInTime > 0.f ? FMath::Clamp(PhaseTime / Settings->LoadingFadeInTime, 0.f, 1.f) : 1.f;
		SetOpacity(Alpha);
		if (Alpha >= 1.f && ++CoveredFrames > Settings->LoadingCoverFrames)
		{
			Phase = EPhase::Holding;
			PhaseTime = 0.f;
			TFunction<void()> Work = MoveTemp(PendingWork);
			PendingWork = nullptr;
			RA_PROFILE_MARK(TEXT("RA LoadingWork"));
			if (Work)
			{
				Work();
			}
		}
		break;
	}
	case EPhase::Holding:
		SetOpacity(1.f);
		// 던전 액터를 나눠 만드는 중(웜업)이면 끝날 때까지 덮어 둔다.
		if (PhaseTime >= Settings->LoadingMinDuration && !UObjectPoolSubsys::IsWarmupPending(GetGameInstance()->GetWorld()))
		{
			// 입력을 먼저 풀고 화면을 걷는다(2026-12-13 사용자 결정)
			RA_PROFILE_MARK(TEXT("RA LoadingEnd"));
			Phase = EPhase::FadingOut;
			PhaseTime = 0.f;
			if (Widget)
			{
				Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
		}
		break;
	case EPhase::FadingOut:
	{
		const float Alpha = Settings->LoadingFadeOutTime > 0.f ? 1.f - FMath::Clamp(PhaseTime / Settings->LoadingFadeOutTime, 0.f, 1.f) : 0.f;
		SetOpacity(Alpha);
		if (Alpha <= 0.f)
		{
			Phase = EPhase::Idle;
			RemoveWidget();
			OnLoadingFinished.Broadcast();
			TickerHandle.Reset();
			return false;
		}
		break;
	}
	default:
		TickerHandle.Reset();
		return false;
	}
	return true;
}

void ULoadingScreenSubsys::ShowWidget()
{
	if (Widget && Widget->IsInViewport())
	{
		Widget->SetVisibility(ESlateVisibility::Visible);
		return;
	}
	UClass* WidgetClass = GetDefault<UExpeditionDS>()->LoadingScreenClass.LoadSynchronous();
	UGameInstance* GameInstance = GetGameInstance();
	if (!WidgetClass || !GameInstance)
	{
		return;
	}
	Widget = CreateWidget<UUserWidget>(GameInstance, WidgetClass);
	if (Widget)
	{
		Widget->SetVisibility(ESlateVisibility::Visible);
		Widget->AddToViewport(LoadingScreenZOrder);
	}
}

void ULoadingScreenSubsys::RemoveWidget()
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
}

void ULoadingScreenSubsys::SetOpacity(float Opacity)
{
	if (Widget)
	{
		Widget->SetRenderOpacity(Opacity);
	}
}

void ULoadingScreenSubsys::HandlePreLoadMap(const FString& MapName)
{
	if (Phase != EPhase::Idle)
	{
		bMapLoading = true;
	}
}

void ULoadingScreenSubsys::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!bMapLoading)
	{
		return;
	}
	bMapLoading = false;
	// 옛 맵의 위젯은 맵과 함께 화면에서 빠졌다. 새 맵에 다시 덮고 그때부터 최소 시간을 센다.
	Widget = nullptr;
	ShowWidget();
	SetOpacity(1.f);
	Phase = EPhase::Holding;
	PhaseTime = 0.f;
	UE_LOG(LogLoadingScreen, Log, TEXT("새 맵 %s: 로딩 화면 유지"), *GetNameSafe(LoadedWorld));
}
