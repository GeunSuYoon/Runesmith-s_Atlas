#include "Widget/RuneSocketSlotWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/Texture2D.h"

void URuneSocketSlotWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (SlotButton)
	{
		SlotButton->OnClicked.AddUniqueDynamic(this, &URuneSocketSlotWdgt::HandleClicked);
	}
}

void URuneSocketSlotWdgt::NativeDestruct()
{
	if (SlotButton)
	{
		SlotButton->OnClicked.RemoveDynamic(this, &URuneSocketSlotWdgt::HandleClicked);
	}
	Super::NativeDestruct();
}

void URuneSocketSlotWdgt::SetSocket(int32 InIndex, ERuneSocketState InState, URuneDefinitionDA* Rune)
{
	Index = InIndex;
	State = InState;

	if (Icon)
	{
		UTexture2D* Texture = Rune ? Rune->Icon.LoadSynchronous() : nullptr;
		Icon->SetBrushFromTexture(Texture);
		Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (NameText)
	{
		NameText->SetText(Rune ? Rune->DisplayName : FText::GetEmpty());
	}
	if (PermanentMark)
	{
		PermanentMark->SetVisibility(State == ERuneSocketState::Permanent ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (TemporaryMark)
	{
		TemporaryMark->SetVisibility(State == ERuneSocketState::Temporary ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (EmptyMark)
	{
		EmptyMark->SetVisibility(State == ERuneSocketState::Empty ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void URuneSocketSlotWdgt::SetClickable(bool bClickable)
{
	if (SlotButton)
	{
		SlotButton->SetIsEnabled(bClickable);
	}
}

void URuneSocketSlotWdgt::SetSelected(bool bSelected)
{
	if (SelectedFrame)
	{
		SelectedFrame->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void URuneSocketSlotWdgt::HandleClicked()
{
	if (SlotButton && SlotButton->GetIsEnabled())
	{
		OnSocketClicked.Broadcast(Index);
	}
}
