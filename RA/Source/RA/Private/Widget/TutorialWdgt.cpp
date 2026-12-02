#include "Widget/TutorialWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Subsystem/TutorialSubsys.h"
#include "TimerManager.h"

void UTutorialWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
	{
		Tutorial->OnTutorialChanged.AddUniqueDynamic(this, &UTutorialWdgt::HandleTutorialChanged);
		Tutorial->OnTutorialFinished.AddUniqueDynamic(this, &UTutorialWdgt::HandleTutorialFinished);
	}
	if (SkipButton)
	{
		SkipButton->OnClicked.AddUniqueDynamic(this, &UTutorialWdgt::HandleSkipClicked);
	}
	Refresh();
}

void UTutorialWdgt::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CompletedTimer);
		if (UTutorialSubsys* Tutorial = World->GetSubsystem<UTutorialSubsys>())
		{
			Tutorial->OnTutorialChanged.RemoveDynamic(this, &UTutorialWdgt::HandleTutorialChanged);
			Tutorial->OnTutorialFinished.RemoveDynamic(this, &UTutorialWdgt::HandleTutorialFinished);
		}
	}
	if (SkipButton)
	{
		SkipButton->OnClicked.RemoveDynamic(this, &UTutorialWdgt::HandleSkipClicked);
	}
	bShowingCompleted = false;
	Super::NativeDestruct();
}

void UTutorialWdgt::Refresh()
{
	UWorld* World = GetWorld();
	const UTutorialSubsys* Tutorial = World ? World->GetSubsystem<UTutorialSubsys>() : nullptr;
	FTutorialStep Step;
	const bool bHasStep = Tutorial && Tutorial->GetCurrentStep(Step);
	if (bHasStep)
	{
		World->GetTimerManager().ClearTimer(CompletedTimer);
		bShowingCompleted = false;
		if (StepTitleText)
		{
			StepTitleText->SetText(Step.Title);
		}
		if (StepDescriptionText)
		{
			StepDescriptionText->SetText(Step.Description);
		}
		if (StepCounterText)
		{
			StepCounterText->SetText(FText::FormatNamed(StepCounterFormat,
				TEXT("Index"), Tutorial->GetCurrentStepIndex() + 1, TEXT("Count"), Tutorial->GetNumSteps()));
		}
		if (ProgressText)
		{
			const bool bShowProgress = Step.RequiredCount > 1;
			ProgressText->SetVisibility(bShowProgress ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			if (bShowProgress)
			{
				ProgressText->SetText(FText::FormatNamed(ProgressFormat,
					TEXT("Current"), Tutorial->GetCurrentProgress(), TEXT("Required"), Step.RequiredCount));
			}
		}
		if (CompletedText)
		{
			// Keep the message in the widget after the subsystem clears its active definition.
			CompletedText->SetText(Tutorial->GetActiveDefinition()->CompletedMessage);
		}
	}

	if (TutorialRoot)
	{
		TutorialRoot->SetVisibility(bHasStep ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CompletedPanel)
	{
		CompletedPanel->SetVisibility(bShowingCompleted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	SetVisibility(bHasStep || bShowingCompleted ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UTutorialWdgt::HandleTutorialChanged()
{
	Refresh();
}

void UTutorialWdgt::HandleTutorialFinished(bool bSkipped)
{
	UWorld* World = GetWorld();
	if (bSkipped || !CompletedPanel || !World || CompletedDisplayTime <= 0.f)
	{
		HideCompleted();
		return;
	}

	bShowingCompleted = true;
	Refresh();
	World->GetTimerManager().SetTimer(CompletedTimer, this, &UTutorialWdgt::HideCompleted, CompletedDisplayTime, false);
}

void UTutorialWdgt::HandleSkipClicked()
{
	if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
	{
		Tutorial->SkipTutorial();
	}
}

void UTutorialWdgt::HideCompleted()
{
	bShowingCompleted = false;
	Refresh();
}
