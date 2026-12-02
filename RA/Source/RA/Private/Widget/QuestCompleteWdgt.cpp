#include "Widget/QuestCompleteWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/QuestDefinitionDA.h"

void UQuestCompleteWdgt::ShowQuest(UQuestDefinitionDA* Quest)
{
	if (!Quest)
	{
		return;
	}

	if (TitleText)
	{
		TitleText->SetText(Quest->CompletionTitle);
	}
	if (MessageText)
	{
		MessageText->SetText(Quest->CompletionMessage);
	}
	if (QuestNameText)
	{
		QuestNameText->SetText(Quest->GetDisplayNameSafe());
	}
	OnQuestShown();
}

void UQuestCompleteWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void UQuestCompleteWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton)
	{
		CloseButton->OnClicked.AddUniqueDynamic(this, &UQuestCompleteWdgt::HandleCloseClicked);
	}
}

void UQuestCompleteWdgt::HandleCloseClicked()
{
	RequestClose();
}
