#include "Widget/TownHUDWdgt.h"

#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownHUDWdgt::Refresh()
{
}

void UTownHUDWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownHUDWdgt::NativeDestruct()
{
	Super::NativeDestruct();
}

UExpeditionSubsys* UTownHUDWdgt::GetExpeditionSubsys() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

void UTownHUDWdgt::HandleTownStateChanged()
{
}

void UTownHUDWdgt::HandleSellPendingClicked()
{
}

void UTownHUDWdgt::HandleStorePendingClicked()
{
}
