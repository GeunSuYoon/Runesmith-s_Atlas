#include "Widget/QuestCompleteWdgt.h"

#include "Components/Button.h"
#include "Data/QuestDefinitionDA.h"

// ShowQuest 본문은 T034(Codex)가 채운다. 헤더의 동작 계약을 따른다.

void UQuestCompleteWdgt::ShowQuest(UQuestDefinitionDA* Quest)
{
	// T034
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
