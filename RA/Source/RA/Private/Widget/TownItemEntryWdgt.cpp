#include "Widget/TownItemEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Engine/Texture2D.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownItemEntryWdgt::SetEntry(int32 InIndex, const FItemStack& Stack, const UItemDefinitionDA* Definition, int32 Price)
{
	EntryIndex = InIndex;
	NameText->SetText(Definition ? Definition->DisplayName : FText::FromName(Stack.ItemId.PrimaryAssetName));

	if (Icon)
	{
		UTexture2D* Texture = Definition ? Definition->Icon.Get() : nullptr;
		Icon->SetBrushFromTexture(Texture);
		Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), FText::AsNumber(Stack.Count));
		CountText->SetText(FText::Format(CountFormat, Args));
	}
	if (PriceText)
	{
		if (Price > 0)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Price"), FText::AsNumber(Price));
			PriceText->SetText(FText::Format(PriceFormat, Args));
		}
		PriceText->SetVisibility(Price > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownItemEntryWdgt::SetAction(const FText& Label, bool bEnabled)
{
	if (ActionLabel)
	{
		ActionLabel->SetText(Label);
	}
	if (ActionButton)
	{
		const bool bHasAction = !Label.IsEmpty();
		ActionButton->SetVisibility(bHasAction ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		ActionButton->SetIsEnabled(bHasAction && bEnabled);
	}
}

void UTownItemEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (ActionButton)
	{
		ActionButton->OnClicked.AddUniqueDynamic(this, &UTownItemEntryWdgt::HandleActionClicked);
	}
}

void UTownItemEntryWdgt::HandleActionClicked()
{
	if (EntryIndex != INDEX_NONE && ActionButton && ActionButton->GetIsEnabled())
	{
		OnActionClicked.Broadcast(EntryIndex);
	}
}
