#include "Widget/InteractPromptWdgt.h"

#include "Components/TextBlock.h"

void UInteractPromptWdgt::SetLabel(const FText& Label)
{
	if (LabelText)
	{
		LabelText->SetText(Label.IsEmpty() ? DefaultLabel : Label);
	}
}
