#include "Widget/TownQuestBoardWdgt.h"

#include "Components/PanelWidget.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/QuestSubsys.h"
#include "Widget/TownQuestEntryWdgt.h"

void UTownQuestBoardWdgt::Refresh()
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UQuestSubsys* Quests = GameInstance ? GameInstance->GetSubsystem<UQuestSubsys>() : nullptr;
	if (!Quests)
	{
		return;
	}

	const TArray<UQuestDefinitionDA*> VisibleQuests = Quests->GetVisibleQuests();
	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(VisibleQuests.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	while (QuestList && EntryClass && Entries.Num() < VisibleQuests.Num())
	{
		UTownQuestEntryWdgt* Entry = CreateWidget<UTownQuestEntryWdgt>(this, EntryClass);
		if (!Entry || !QuestList->AddChild(Entry))
		{
			break;
		}
		Entries.Add(Entry);
	}

	int32 Index = 0;
	for (; Index < FMath::Min(Entries.Num(), VisibleQuests.Num()); ++Index)
	{
		UQuestDefinitionDA* Quest = VisibleQuests[Index];
		Entries[Index]->SetQuest(Quest, Quests->IsQuestCompleted(Quest->GetPrimaryAssetId()));
		Entries[Index]->SetVisibility(ESlateVisibility::Visible);
	}
	for (; Index < Entries.Num(); ++Index)
	{
		Entries[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTownQuestBoardWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownQuestBoardWdgt::HandleTownStateChanged);
		}
	}
	Refresh();
}

void UTownQuestBoardWdgt::NativeDestruct()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownQuestBoardWdgt::HandleTownStateChanged);
		}
	}
	Super::NativeDestruct();
}

void UTownQuestBoardWdgt::HandleTownStateChanged()
{
	Refresh();
}
