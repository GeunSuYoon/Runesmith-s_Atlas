#include "Widget/RuneChoiceWdgt.h"

#include "Component/RuneCombatComp.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Widget/RuneChoiceEntryWdgt.h"
#include "Widget/RuneSocketSlotWdgt.h"

void URuneChoiceWdgt::SetRequest(const FRuneChoiceRequest& Request)
{
	SetReplacePanelVisible(false);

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
		Entry->SetChoiceOwner(this);
		Entry->SetChoice(Index, Rune, CurrentStack);
		Entry->SetSelectable(true);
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
	if (ReplaceBackButton)
	{
		ReplaceBackButton->OnClicked.AddUniqueDynamic(this, &URuneChoiceWdgt::HandleReplaceBackClicked);
	}
	if (ReplaceCancelButton)
	{
		ReplaceCancelButton->OnClicked.AddUniqueDynamic(this, &URuneChoiceWdgt::HandleReplaceCancelClicked);
	}
	SetReplacePanelVisible(false);
}

void URuneChoiceWdgt::NativeDestruct()
{
	if (RerollButton)
	{
		RerollButton->OnClicked.RemoveDynamic(this, &URuneChoiceWdgt::HandleRerollClicked);
	}
	if (ReplaceBackButton)
	{
		ReplaceBackButton->OnClicked.RemoveDynamic(this, &URuneChoiceWdgt::HandleReplaceBackClicked);
	}
	if (ReplaceCancelButton)
	{
		ReplaceCancelButton->OnClicked.RemoveDynamic(this, &URuneChoiceWdgt::HandleReplaceCancelClicked);
	}
	Super::NativeDestruct();
}

void URuneChoiceWdgt::HandleRerollClicked()
{
	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (PendingChoiceIndex == INDEX_NONE && RuneChoice && RuneChoice->RerollRuneChoice())
	{
		SetRequest(RuneChoice->GetPendingRequest());
	}
}

// ============================================================================
// 소켓이 다 찼을 때 교체 (M2-2) — 본문 T024
// ============================================================================

void URuneChoiceWdgt::SelectChoice(int32 ChoiceIndex)
{
	if (PendingChoiceIndex != INDEX_NONE)
	{
		return;
	}

	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (RuneChoice && RuneChoice->ConfirmRuneChoice(ChoiceIndex))
	{
		return;
	}

	if (!RuneChoice || !RuneChoice->IsTempSocketFull() || !ReplacePanel || !ReplaceSlotContainer || !ReplaceSlotClass)
	{
		SetReplacePanelVisible(false);
		return;
	}

	const FRuneChoiceRequest& Request = RuneChoice->GetPendingRequest();
	if (!Request.Choices.IsValidIndex(ChoiceIndex) || !IsValid(Request.Choices[ChoiceIndex].Get()))
	{
		SetReplacePanelVisible(false);
		return;
	}

	const APawn* Chooser = Request.Chooser.Get();
	const URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;
	if (!RuneCombat)
	{
		SetReplacePanelVisible(false);
		return;
	}

	const TArray<URuneDefinitionDA*> TempRunes = RuneCombat->GetRunTempRunes();
	while (ReplaceSlotWidgets.Num() > TempRunes.Num())
	{
		ReplaceSlotWidgets.Last()->RemoveFromParent();
		ReplaceSlotWidgets.Pop();
	}
	while (ReplaceSlotWidgets.Num() < TempRunes.Num())
	{
		URuneSocketSlotWdgt* SlotWidget = CreateWidget<URuneSocketSlotWdgt>(this, ReplaceSlotClass);
		if (!SlotWidget || !ReplaceSlotContainer->AddChild(SlotWidget))
		{
			SetReplacePanelVisible(false);
			return;
		}
		SlotWidget->OnSocketClicked.AddUniqueDynamic(this, &URuneChoiceWdgt::HandleReplaceSlotClicked);
		ReplaceSlotWidgets.Add(SlotWidget);
	}
	for (int32 Index = 0; Index < ReplaceSlotWidgets.Num(); ++Index)
	{
		URuneSocketSlotWdgt* SlotWidget = ReplaceSlotWidgets[Index];
		SlotWidget->SetSocket(Index, ERuneSocketState::Temporary, TempRunes[Index]);
		SlotWidget->SetClickable(true);
		SlotWidget->SetSelected(false);
	}

	PendingChoiceIndex = ChoiceIndex;
	SetReplacePanelVisible(true);
}

void URuneChoiceWdgt::HandleReplaceSlotClicked(int32 SlotIndex)
{
	if (PendingChoiceIndex == INDEX_NONE || !ReplaceSlotWidgets.IsValidIndex(SlotIndex))
	{
		return;
	}

	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (!RuneChoice || !RuneChoice->ConfirmRuneChoiceReplacing(PendingChoiceIndex, SlotIndex))
	{
		SetReplacePanelVisible(false);
	}
}

void URuneChoiceWdgt::HandleReplaceBackClicked()
{
	SetReplacePanelVisible(false);
}

void URuneChoiceWdgt::HandleReplaceCancelClicked()
{
	if (PendingChoiceIndex == INDEX_NONE)
	{
		return;
	}

	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (!RuneChoice || !RuneChoice->CancelRuneChoice())
	{
		SetReplacePanelVisible(false);
	}
}

void URuneChoiceWdgt::SetReplacePanelVisible(bool bVisible)
{
	if (!bVisible)
	{
		PendingChoiceIndex = INDEX_NONE;
	}
	if (ReplacePanel)
	{
		ReplacePanel->SetVisibility(bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ChoiceContainer)
	{
		for (UWidget* Child : ChoiceContainer->GetAllChildren())
		{
			if (URuneChoiceEntryWdgt* Entry = Cast<URuneChoiceEntryWdgt>(Child))
			{
				Entry->SetSelectable(!bVisible);
			}
		}
	}
	if (RerollButton)
	{
		UWorld* World = GetWorld();
		const URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
		RerollButton->SetIsEnabled(!bVisible && RuneChoice && RuneChoice->GetRerollsRemaining() > 0);
	}
}
