#include "Subsystem/SaveSubsys.h"

#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Save/RASG.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"

DEFINE_LOG_CATEGORY(LogSave);

// ---- 아래 본문은 T030 (Codex). 계약은 헤더 주석 ----
// 콘솔 명령 RA.SaveDelete·RA.SaveNow(FAutoConsoleCommand, Shipping 제외)도 이 파일에 둔다.

void USaveSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UTownSubsys>();
	Super::Initialize(Collection);
}

void USaveSubsys::Deinitialize()
{
	Super::Deinitialize();
}

bool USaveSubsys::IsSaveEnabled() const
{
	return false;
}

bool USaveSubsys::SaveNow()
{
	return false;
}

bool USaveSubsys::DeleteSave()
{
	return false;
}

void USaveSubsys::HandleTownStateChanged()
{
}

bool USaveSubsys::WritePendingSave(float DeltaTime)
{
	return false;
}

void USaveSubsys::CapturePendingSave()
{
}

UExpeditionSubsys* USaveSubsys::GetExpedition() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}
