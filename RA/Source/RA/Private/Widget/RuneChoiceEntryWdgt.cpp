#include "Widget/RuneChoiceEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "Widget/RuneChoiceWdgt.h"

void URuneChoiceEntryWdgt::SetChoice(int32 InChoiceIndex, URuneDefinitionDA* Rune, int32 CurrentStack)
{
	ChoiceIndex = Rune ? InChoiceIndex : INDEX_NONE;
	SetSelectable(true);

	const int32 NextStack = Rune ? FMath::Min(CurrentStack + 1, Rune->MaxStack) : 0;
	if (NameText)
	{
		NameText->SetText(Rune ? Rune->DisplayName : FText::GetEmpty());
	}
	if (StackText)
	{
		FText StackTextValue;
		if (Rune)
		{
			FFormatNamedArguments Arguments;
			Arguments.Add(TEXT("Current"), CurrentStack);
			Arguments.Add(TEXT("Next"), NextStack);
			Arguments.Add(TEXT("Max"), Rune->MaxStack);
			StackTextValue = FText::Format(StackFormat, Arguments);
		}
		StackText->SetText(StackTextValue);
	}
	if (DescriptionText)
	{
		const FRuneStackLevel* Level = Rune ? Rune->GetStackLevel(NextStack) : nullptr;
		DescriptionText->SetText(Level ? Level->Description : FText::GetEmpty());
	}
	if (Icon)
	{
		UTexture2D* Texture = Rune ? Rune->Icon.LoadSynchronous() : nullptr;
		Icon->SetBrushFromTexture(Texture);
		Icon->SetVisibility(Texture ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void URuneChoiceEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (SelectButton)
	{
		SelectButton->OnClicked.AddUniqueDynamic(this, &URuneChoiceEntryWdgt::HandleSelectClicked);
	}
}

void URuneChoiceEntryWdgt::NativeDestruct()
{
	if (SelectButton)
	{
		SelectButton->OnClicked.RemoveDynamic(this, &URuneChoiceEntryWdgt::HandleSelectClicked);
	}
	Super::NativeDestruct();
}

void URuneChoiceEntryWdgt::HandleSelectClicked()
{
	if (ChoiceIndex == INDEX_NONE || !SelectButton || !SelectButton->GetIsEnabled())
	{
		return;
	}

	if (URuneChoiceWdgt* Owner = OwnerChoice.Get())
	{
		SetSelectable(false);
		Owner->SelectChoice(ChoiceIndex);
		return;
	}

	UWorld* World = GetWorld();
	URuneChoiceSubsys* RuneChoice = World ? World->GetSubsystem<URuneChoiceSubsys>() : nullptr;
	if (RuneChoice)
	{
		SelectButton->SetIsEnabled(false);
		if (!RuneChoice->ConfirmRuneChoice(ChoiceIndex))
		{
			SelectButton->SetIsEnabled(true);
		}
	}
}

void URuneChoiceEntryWdgt::SetSelectable(bool bSelectable)
{
	if (SelectButton)
	{
		SelectButton->SetIsEnabled(bSelectable && ChoiceIndex != INDEX_NONE);
	}
}

void URuneChoiceEntryWdgt::SetChoiceOwner(URuneChoiceWdgt* InOwner)
{
	OwnerChoice = InOwner;
}
