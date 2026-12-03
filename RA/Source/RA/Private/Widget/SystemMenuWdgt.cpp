#include "Widget/SystemMenuWdgt.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/GameOptionSubsys.h"
#include "Subsystem/TutorialSubsys.h"

void USystemMenuWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void USystemMenuWdgt::Refresh()
{
	if (OptionsPanel)
	{
		OptionsPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	HandleQuitCancelClicked();

	if (ExpeditionQuitWarning)
	{
		const UWorld* World = GetWorld();
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
		ExpeditionQuitWarning->SetVisibility(Expedition && Expedition->IsExpeditionActive()
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (SkipTutorialButton)
	{
		UWorld* World = GetWorld();
		const UTutorialSubsys* Tutorial = World ? World->GetSubsystem<UTutorialSubsys>() : nullptr;
		SkipTutorialButton->SetVisibility(Tutorial && Tutorial->IsTutorialActive()
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (CameraShakeCheck)
	{
		if (const UGameOptionSubsys* Options = UGameOptionSubsys::Get(this))
		{
			CameraShakeCheck->SetIsChecked(Options->IsCameraShakeEnabled());
		}
	}
	if (const UGameOptionSubsys* Options = UGameOptionSubsys::Get(this))
	{
		const float Scale = Options->GetMouseSensitivityScale();
		if (MouseSensitivitySlider)
		{
			MouseSensitivitySlider->SetValue(Scale);
		}
		RefreshSensitivityText(Scale);
	}
}

void USystemMenuWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleResumeClicked);
	}
	if (OptionsButton)
	{
		OptionsButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleOptionsClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleQuitClicked);
	}
	if (QuitConfirmButton)
	{
		QuitConfirmButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleQuitConfirmClicked);
	}
	if (QuitCancelButton)
	{
		QuitCancelButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleQuitCancelClicked);
	}
	if (SkipTutorialButton)
	{
		SkipTutorialButton->OnClicked.AddUniqueDynamic(this, &USystemMenuWdgt::HandleSkipTutorialClicked);
	}
	if (CameraShakeCheck)
	{
		CameraShakeCheck->OnCheckStateChanged.AddUniqueDynamic(this, &USystemMenuWdgt::HandleCameraShakeChanged);
	}
	if (MouseSensitivitySlider)
	{
		MouseSensitivitySlider->SetMinValue(UGameOptionSubsys::MouseSensitivityMin);
		MouseSensitivitySlider->SetMaxValue(UGameOptionSubsys::MouseSensitivityMax);
		MouseSensitivitySlider->SetStepSize(0.1f);
		MouseSensitivitySlider->OnValueChanged.AddUniqueDynamic(this, &USystemMenuWdgt::HandleMouseSensitivityChanged);
	}
	Refresh();
}

void USystemMenuWdgt::HandleResumeClicked()
{
	RequestClose();
}

void USystemMenuWdgt::HandleOptionsClicked()
{
	if (OptionsPanel)
	{
		OptionsPanel->SetVisibility(OptionsPanel->IsVisible()
			? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void USystemMenuWdgt::HandleQuitClicked()
{
	if (QuitConfirmPanel)
	{
		QuitConfirmPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		HandleQuitConfirmClicked();
	}
}

void USystemMenuWdgt::HandleQuitConfirmClicked()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
}

void USystemMenuWdgt::HandleQuitCancelClicked()
{
	if (QuitConfirmPanel)
	{
		QuitConfirmPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USystemMenuWdgt::HandleSkipTutorialClicked()
{
	if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
	{
		Tutorial->SkipTutorial();
	}
	RequestClose();
}

void USystemMenuWdgt::HandleCameraShakeChanged(bool bIsChecked)
{
	if (UGameOptionSubsys* Options = UGameOptionSubsys::Get(this))
	{
		Options->SetCameraShakeEnabled(bIsChecked);
	}
}

void USystemMenuWdgt::HandleMouseSensitivityChanged(float Value)
{
	if (UGameOptionSubsys* Options = UGameOptionSubsys::Get(this))
	{
		Options->SetMouseSensitivityScale(Value);
		RefreshSensitivityText(Options->GetMouseSensitivityScale());
	}
}

void USystemMenuWdgt::RefreshSensitivityText(float Value)
{
	if (!MouseSensitivityValue)
	{
		return;
	}
	FNumberFormattingOptions Format;
	Format.MinimumFractionalDigits = 1;
	Format.MaximumFractionalDigits = 1;
	FFormatNamedArguments Args;
	Args.Add(TEXT("Value"), FText::AsNumber(Value, &Format));
	MouseSensitivityValue->SetText(FText::Format(SensitivityFormat, Args));
}
