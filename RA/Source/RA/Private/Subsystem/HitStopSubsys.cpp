#include "Subsystem/HitStopSubsys.h"

void UHitStopSubsys::Deinitialize()
{
	// T014: 진행 중이면 EndHitStop
	Super::Deinitialize();
}

void UHitStopSubsys::RequestHitStop(float Duration, float TimeDilation)
{
	// T014: 헤더의 동작 계약
}

bool UHitStopSubsys::TickHitStop(float DeltaTime)
{
	// T014: EndRealTime이 지나면 EndHitStop 후 false (티커 제거)
	return false;
}

void UHitStopSubsys::EndHitStop()
{
	// T014: 기억한 전역 배율로 되돌리고 티커 제거
}
