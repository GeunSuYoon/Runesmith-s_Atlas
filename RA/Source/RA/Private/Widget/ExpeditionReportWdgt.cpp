#include "Widget/ExpeditionReportWdgt.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Widget/TownItemEntryWdgt.h"

// ---- 아래 본문은 T031 (Codex). 계약은 헤더 주석 ----

void UExpeditionReportWdgt::ShowReport(const FExpeditionReport& Report)
{
}

void UExpeditionReportWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void UExpeditionReportWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UExpeditionReportWdgt::HandleCloseClicked()
{
	RequestClose();
}

void UExpeditionReportWdgt::FillItemList(UPanelWidget* List, const TArray<FItemStack>& Items)
{
}
