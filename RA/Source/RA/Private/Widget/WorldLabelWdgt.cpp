#include "Widget/WorldLabelWdgt.h"

#include "Components/TextBlock.h"

void UWorldLabelWdgt::SetLabel(const FText& Label)
{
	if (LabelText)
	{
		LabelText->SetText(Label);
	}
}
