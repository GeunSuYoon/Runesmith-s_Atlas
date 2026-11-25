#include "Widget/TownScreenWdgt.h"

#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

// 본문은 T004(Codex)에서 채운다. 동작 계약은 헤더 주석과 Docs/Tasks/T004-expedition-loop-code.md를 따른다.

void UTownScreenWdgt::Refresh()
{
}

void UTownScreenWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownScreenWdgt::NativeDestruct()
{
	Super::NativeDestruct();
}

TSharedRef<SWidget> UTownScreenWdgt::RebuildWidget()
{
	return Super::RebuildWidget();
}

void UTownScreenWdgt::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ContentBox.Reset();
}

UExpeditionSubsys* UTownScreenWdgt::GetExpeditionSubsys() const
{
	return nullptr;
}

void UTownScreenWdgt::AddHeaderSection(UExpeditionSubsys& Expedition)
{
}

void UTownScreenWdgt::AddPendingSection(UExpeditionSubsys& Expedition)
{
}

void UTownScreenWdgt::AddStoredMapsSection(UExpeditionSubsys& Expedition)
{
}

void UTownScreenWdgt::AddDepartSection(UExpeditionSubsys& Expedition)
{
}

FReply UTownScreenWdgt::HandleSellPending()
{
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleStorePending()
{
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleSellStoredMap(FGuid MapId)
{
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleDepartStoredMap(FGuid MapId)
{
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleDepartNew(TSoftObjectPtr<UDungeonDefinitionDA> Dungeon)
{
	return FReply::Handled();
}

void UTownScreenWdgt::HandleTownStateChanged()
{
}
