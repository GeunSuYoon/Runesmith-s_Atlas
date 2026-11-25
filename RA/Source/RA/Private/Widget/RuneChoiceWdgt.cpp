#include "Widget/RuneChoiceWdgt.h"

#include "Component/RuneCombatComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Widget/RuneChoiceEntryWdgt.h"

void URuneChoiceWdgt::SetRequest(const FRuneChoiceRequest& Request)
{
	if (SkipButton)
	{
		SkipButton->SetVisibility(Request.bCanSkip ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!ChoiceContainer || !EntryWidgetClass)
	{
		return;
	}

	const APawn* Chooser = Request.Chooser.Get();
	const URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;

	for (int32 Index = 0; Index < Request.Choices.Num(); ++Index)
	{
		URuneChoiceEntryWdgt* Entry = Cast<URuneChoiceEntryWdgt>(ChoiceContainer->GetChildAt(Index));
		if (!Entry || Entry->GetClass() != EntryWidgetClass.Get())
		{
			// 유지할 수 있는 앞쪽 항목은 그대로 두고 이 위치부터 다시 채운다.
			while (ChoiceContainer->GetChildrenCount() > Index)
			{
				ChoiceContainer->RemoveChildAt(ChoiceContainer->GetChildrenCount() - 1);
			}
			Entry = CreateWidget<URuneChoiceEntryWdgt>(GetOwningPlayer(), EntryWidgetClass);
			if (!Entry || !ChoiceContainer->AddChild(Entry))
			{
				break;
			}
		}

		URuneDefinitionDA* Rune = Request.Choices[Index];
		const int32 CurrentStack = RuneCombat && Rune ? RuneCombat->GetStackCount(Rune->GetRuneId()) : 0;
		Entry->SetChoice(Index, Rune, CurrentStack);
	}

	while (ChoiceContainer->GetChildrenCount() > Request.Choices.Num())
	{
		ChoiceContainer->RemoveChildAt(ChoiceContainer->GetChildrenCount() - 1);
	}
}

void URuneChoiceWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (SkipButton)
	{
		SkipButton->OnClicked.AddUniqueDynamic(this, &URuneChoiceWdgt::HandleSkipClicked);
	}
}

void URuneChoiceWdgt::NativeDestruct()
{
	if (SkipButton)
	{
		SkipButton->OnClicked.RemoveDynamic(this, &URuneChoiceWdgt::HandleSkipClicked);
	}
	Super::NativeDestruct();
}

void URuneChoiceWdgt::HandleSkipClicked()
{
	if (UWorld* World = GetWorld())
	{
		if (URuneChoiceSubsys* RuneChoice = World->GetSubsystem<URuneChoiceSubsys>())
		{
			RuneChoice->SkipRuneChoice();
		}
	}
}
