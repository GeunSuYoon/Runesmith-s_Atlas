#include "Widget/BackpackWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

void UBackpackWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshBackpack();
}

void UBackpackWdgt::RefreshBackpack()
{
	SyncSlotWidgets(SlotContainer, BackpackSlotCount, BackpackSlots);
	SyncSlotWidgets(SafePouchContainer, SafePouchSlotCount, SafePouchSlots);
	if (PlaceholderText)
	{
		PlaceholderText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UBackpackWdgt::SyncSlotWidgets(UPanelWidget* Container, int32 Count, TArray<TObjectPtr<UUserWidget>>& InOutSlots)
{
	if (!Container)
	{
		return;
	}

	Count = FMath::Max(Count, 0);
	while (InOutSlots.Num() > Count)
	{
		InOutSlots.Last()->RemoveFromParent();
		InOutSlots.Pop();
	}

	while (SlotWidgetClass && InOutSlots.Num() < Count)
	{
		UUserWidget* SlotWidget = CreateWidget<UUserWidget>(this, SlotWidgetClass);
		if (!SlotWidget || !Container->AddChild(SlotWidget))
		{
			break;
		}
		InOutSlots.Add(SlotWidget);
	}
}
