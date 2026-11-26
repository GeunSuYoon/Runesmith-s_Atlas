#include "Subsystem/HitStopSubsys.h"

#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"

void UHitStopSubsys::Deinitialize()
{
	EndHitStop();
	Super::Deinitialize();
}

void UHitStopSubsys::RequestHitStop(float Duration, float TimeDilation)
{
	if (Duration <= 0.f || !GetWorld())
	{
		return;
	}

	const double RequestedEndTime = FPlatformTime::Seconds() + Duration;
	if (bActive)
	{
		EndRealTime = FMath::Max(EndRealTime, RequestedEndTime);
		if (TimeDilation < ActiveTimeDilation)
		{
			UGameplayStatics::SetGlobalTimeDilation(this, TimeDilation);
			ActiveTimeDilation = UGameplayStatics::GetGlobalTimeDilation(this);
		}
		return;
	}

	SavedTimeDilation = UGameplayStatics::GetGlobalTimeDilation(this);
	UGameplayStatics::SetGlobalTimeDilation(this, TimeDilation);
	ActiveTimeDilation = UGameplayStatics::GetGlobalTimeDilation(this);
	EndRealTime = RequestedEndTime;
	bActive = true;
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHitStopSubsys::TickHitStop));
}

bool UHitStopSubsys::TickHitStop(float DeltaTime)
{
	if (FPlatformTime::Seconds() < EndRealTime)
	{
		return true;
	}

	EndHitStop();
	return false;
}

void UHitStopSubsys::EndHitStop()
{
	if (!bActive)
	{
		return;
	}

	bActive = false;
	FTSTicker::RemoveTicker(TickerHandle);
	TickerHandle.Reset();
	if (GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, SavedTimeDilation);
	}
}
