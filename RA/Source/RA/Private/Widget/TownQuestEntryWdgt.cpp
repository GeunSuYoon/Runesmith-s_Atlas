#include "Widget/TownQuestEntryWdgt.h"

#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/QuestDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Subsystem/QuestSubsys.h"

void UTownQuestEntryWdgt::SetQuest(UQuestDefinitionDA* Quest, bool bCompleted)
{
	if (!Quest)
	{
		return;
	}

	if (NameText)
	{
		NameText->SetText(Quest->GetDisplayNameSafe());
	}
	if (DescriptionText)
	{
		DescriptionText->SetText(Quest->Description);
		DescriptionText->SetVisibility(Quest->Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (ConditionText)
	{
		TArray<FText> Lines;
		if (const UQuestSubsys* Quests = UGameInstance::GetSubsystem<UQuestSubsys>(GetGameInstance()))
		{
			for (const FQuestConditionState& Condition : Quests->GetConditionStates(Quest, nullptr))
			{
				FFormatNamedArguments Args;
				Args.Add(TEXT("Label"), Condition.Label);
				Args.Add(TEXT("Required"), FText::AsNumber(Condition.Required));
				const FText& Format = Condition.Kind == EQuestConditionKind::Mark ? MarkConditionFormat : KillConditionFormat;
				Lines.Add(FText::Format(Format, Args));
			}
		}
		Lines.Add(ReturnConditionText);
		ConditionText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
	}
	if (RewardText)
	{
		if (!Quest->RewardDescription.IsEmpty())
		{
			RewardText->SetText(Quest->RewardDescription);
		}
		else
		{
			TArray<FText> Lines;
			if (Quest->RewardGold > 0)
			{
				FFormatNamedArguments Args;
				Args.Add(TEXT("Gold"), FText::AsNumber(Quest->RewardGold));
				Lines.Add(FText::Format(RewardGoldFormat, Args));
			}
			for (const FItemStack& Stack : Quest->RewardItems)
			{
				const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(Stack.ItemId);
				FFormatNamedArguments Args;
				Args.Add(TEXT("Item"), Item && !Item->DisplayName.IsEmpty()
					? Item->DisplayName : FText::FromName(Stack.ItemId.PrimaryAssetName));
				Args.Add(TEXT("Count"), FText::AsNumber(Stack.Count));
				Lines.Add(FText::Format(RewardItemFormat, Args));
			}
			for (const FPrimaryAssetId& RuneId : Quest->RewardRunes)
			{
				const URuneDefinitionDA* Rune = Cast<URuneDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(RuneId).TryLoad());
				FFormatNamedArguments Args;
				Args.Add(TEXT("Rune"), Rune && !Rune->DisplayName.IsEmpty()
					? Rune->DisplayName : FText::FromName(RuneId.PrimaryAssetName));
				Lines.Add(FText::Format(RewardRuneFormat, Args));
			}
			RewardText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
		}
	}
	if (CompletedMark)
	{
		CompletedMark->SetVisibility(bCompleted ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (ActiveMark)
	{
		ActiveMark->SetVisibility(bCompleted ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
}
