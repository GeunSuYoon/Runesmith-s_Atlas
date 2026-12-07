#include "Widget/InteractPromptWdgt.h"

#include "Components/TextBlock.h"

void UInteractPromptWdgt::SetLabel(const FText& Label, int32 Index, int32 Count)
{
	if (!LabelText)
	{
		return;
	}
	const FText Name = Label.IsEmpty() ? DefaultLabel : Label;
	if (Count < 2 || Index == INDEX_NONE)
	{
		LabelText->SetText(Name);
		return;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Label"), Name);
	Args.Add(TEXT("Index"), FText::AsNumber(Index + 1));
	Args.Add(TEXT("Count"), FText::AsNumber(Count));
	LabelText->SetText(FText::Format(CycleFormat, Args));
}
