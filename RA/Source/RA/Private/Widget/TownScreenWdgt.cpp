#include "Widget/TownScreenWdgt.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/TownDepartEntryWdgt.h"
#include "Widget/TownStoredMapEntryWdgt.h"

void UTownScreenWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// TODO(T006): 버튼 연결, BuildDepartEntries, OnTownStateChanged 구독, Refresh
}

void UTownScreenWdgt::NativeDestruct()
{
	// TODO(T006): 구독 해제

	Super::NativeDestruct();
}

void UTownScreenWdgt::Refresh()
{
	// TODO(T006)
}

UExpeditionSubsys* UTownScreenWdgt::GetExpeditionSubsys() const
{
	// TODO(T006): 디자인 타임이면 nullptr
	return nullptr;
}

void UTownScreenWdgt::RefreshGold(const UExpeditionSubsys& Expedition)
{
	// TODO(T006)
}

void UTownScreenWdgt::RefreshPending(const UExpeditionSubsys& Expedition)
{
	// TODO(T006)
}

void UTownScreenWdgt::RefreshStoredMaps(const UExpeditionSubsys& Expedition)
{
	// TODO(T006)
}

void UTownScreenWdgt::RefreshDepartEntries(const UExpeditionSubsys& Expedition)
{
	// TODO(T006)
}

void UTownScreenWdgt::BuildDepartEntries()
{
	// TODO(T006)
}

void UTownScreenWdgt::HandleTownStateChanged()
{
	// TODO(T006)
}

void UTownScreenWdgt::HandleSellPendingClicked()
{
	// TODO(T006)
}

void UTownScreenWdgt::HandleStorePendingClicked()
{
	// TODO(T006)
}
