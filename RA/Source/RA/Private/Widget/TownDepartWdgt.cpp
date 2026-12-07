#include "Widget/TownDepartWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ExpeditionDS.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/TownDepartEntryWdgt.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownDepartWdgt::RefreshFacility()
{
	const UExpeditionSubsys* Expedition = GetExpeditionSubsys();
	const bool bCanDepart = Expedition && Expedition->CanDepart();
	for (UTownDepartEntryWdgt* Entry : DepartEntries)
	{
		Entry->SetCanDepart(bCanDepart);
	}

	const UTownSubsys* Town = GetTownSubsys();
	if (LoadoutCountValue)
	{
		int32 Used = 0;
		if (Town)
		{
			for (const FItemStack& Stack : Town->GetPreparedLoadout())
			{
				Used += Stack.IsEmpty() ? 0 : 1;
			}
		}
		LoadoutCountValue->SetText(FText::AsNumber(Used));
	}
	if (LoadoutCapacityValue)
	{
		LoadoutCapacityValue->SetText(FText::AsNumber(Town ? Town->GetLoadoutCapacity() : 0));
	}
	if (PendingNotice)
	{
		PendingNotice->SetVisibility(Expedition && Expedition->HasPendingResult()
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownDepartWdgt::OnFacilitySet()
{
	const TArray<TSoftObjectPtr<UDungeonDefinitionDA>>& Dungeons = GetDefault<UExpeditionDS>()->ExpeditionDungeons;
	while (DepartList && DepartEntryClass && DepartEntries.Num() < Dungeons.Num())
	{
		UTownDepartEntryWdgt* Entry = CreateWidget<UTownDepartEntryWdgt>(this, DepartEntryClass);
		if (!Entry || !DepartList->AddChild(Entry))
		{
			break;
		}

		Entry->SetDungeon(Dungeons[DepartEntries.Num()]);
		DepartEntries.Add(Entry);
	}
}
