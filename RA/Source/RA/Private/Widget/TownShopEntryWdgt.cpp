#include "Widget/TownShopEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Engine/Texture2D.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownShopEntryWdgt::SetEntry(int32 InIndex, const UItemDefinitionDA* Definition, int32 Price, bool bUnlocked, int32 RequiredSpent, int32 OwnedCount, bool bCanBuy)
{
	EntryIndex = InIndex;
	SetVisibility(Definition ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (BuyButton)
	{
		BuyButton->SetIsEnabled(Definition && bUnlocked && bCanBuy);
	}
	if (!Definition)
	{
		return;
	}

	if (NameText)
	{
		NameText->SetText(Definition->DisplayName);
	}
	if (DescriptionText)
	{
		DescriptionText->SetText(Definition->Description);
	}
	if (Icon)
	{
		Icon->SetBrushFromTexture(Definition->Icon.Get());
		Icon->SetVisibility(Definition->Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (PriceText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Price"), FText::AsNumber(Price));
		PriceText->SetText(FText::Format(PriceFormat, Args));
	}
	if (OwnedText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Owned"), FText::AsNumber(OwnedCount));
		OwnedText->SetText(FText::Format(OwnedFormat, Args));
	}
	if (LockedPanel)
	{
		LockedPanel->SetVisibility(bUnlocked ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (LockedText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Required"), FText::AsNumber(RequiredSpent));
		LockedText->SetText(FText::Format(LockedFormat, Args));
		LockedText->SetVisibility(bUnlocked ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UTownShopEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (BuyButton)
	{
		BuyButton->OnClicked.AddUniqueDynamic(this, &UTownShopEntryWdgt::HandleBuyClicked);
	}
}

void UTownShopEntryWdgt::HandleBuyClicked()
{
	if (EntryIndex != INDEX_NONE && BuyButton && BuyButton->GetIsEnabled())
	{
		OnBuyClicked.Broadcast(EntryIndex);
	}
}
