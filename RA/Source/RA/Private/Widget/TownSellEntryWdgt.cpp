#include "Widget/TownSellEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownSellEntryWdgt::SetEntry(int32 InIndex, const FText& Name, UTexture2D* InIcon, const FText& GradeName, const FLinearColor& GradeColor, int32 Price, bool bCanSell)
{
	EntryIndex = InIndex;
	if (NameText)
	{
		NameText->SetText(Name);
	}
	if (Icon)
	{
		Icon->SetBrushFromTexture(InIcon);
		Icon->SetVisibility(InIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (GradeText)
	{
		GradeText->SetText(GradeName);
		GradeText->SetColorAndOpacity(GradeColor);
		GradeText->SetVisibility(GradeName.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (PriceText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Price"), FText::AsNumber(Price));
		PriceText->SetText(Price > 0 ? FText::Format(PriceFormat, Args) : NoPriceText);
	}
	if (SellButton)
	{
		SellButton->SetIsEnabled(bCanSell);
	}
}

void UTownSellEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (SellButton)
	{
		SellButton->OnClicked.AddUniqueDynamic(this, &UTownSellEntryWdgt::HandleSellClicked);
	}
}

void UTownSellEntryWdgt::HandleSellClicked()
{
	if (EntryIndex != INDEX_NONE && SellButton && SellButton->GetIsEnabled())
	{
		OnSellClicked.Broadcast(EntryIndex);
	}
}
