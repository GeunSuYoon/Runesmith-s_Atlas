#include "Widget/RuneChoiceWdgt.h"

#include "Component/RuneCombatComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Widget/RuneChoiceEntryWdgt.h"

void URuneChoiceWdgt::SetRequest(const FRuneChoiceRequest& Request)
{
	if (RerollCountValue)
	{
		RerollCountValue->SetText(FText::AsNumber(Request.RerollsRemaining));
	}
	if (RerollMaxValue)
	{
		RerollMaxValue->SetText(FText::AsNumber(Request.RerollsMax));
	}
	if (RerollButton)
	{
		RerollButton->SetIsEnabled(Request.RerollsRemaining > 0);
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

	if (RerollButton)
	{
		RerollButton->OnClicked.AddUniqueDynamic(this, &URuneChoiceWdgt::HandleRerollClicked);
	}
}

void URuneChoiceWdgt::NativeDestruct()
{
	if (RerollButton)
	{
		RerollButton->OnClicked.RemoveDynamic(this, &URuneChoiceWdgt::HandleRerollClicked);
	}
	Super::NativeDestruct();
}

void URuneChoiceWdgt::HandleRerollClicked()
{
	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (RuneChoice && RuneChoice->RerollRuneChoice())
	{
		SetRequest(RuneChoice->GetPendingRequest());
	}
}

// ============================================================================
// 소켓이 다 찼을 때 교체 (M2-2) — 본문 T024
// ============================================================================

void URuneChoiceWdgt::SelectChoice(int32 ChoiceIndex)
{
	// TODO(T024): 계약대로 구현. 지금은 예전 동작(바로 확정)만 한다.
	if (URuneChoiceSubsys* RuneChoice = GetWorld() ? GetWorld()->GetSubsystem<URuneChoiceSubsys>() : nullptr)
	{
		RuneChoice->ConfirmRuneChoice(ChoiceIndex);
	}
}

void URuneChoiceWdgt::HandleReplaceSlotClicked(int32 SlotIndex)
{
	// TODO(T024)
}

void URuneChoiceWdgt::HandleReplaceBackClicked()
{
	// TODO(T024)
}

void URuneChoiceWdgt::HandleReplaceCancelClicked()
{
	// TODO(T024)
}

void URuneChoiceWdgt::SetReplacePanelVisible(bool bVisible)
{
	// TODO(T024)
}
