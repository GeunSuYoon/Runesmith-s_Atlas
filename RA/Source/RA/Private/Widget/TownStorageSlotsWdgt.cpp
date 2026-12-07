#include "Widget/TownStorageSlotsWdgt.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/InventorySlotDDO.h"
#include "Widget/InventorySlotWdgt.h"

namespace
{
	UGameInstance* GetRuntimeGameInstance(const UUserWidget* Widget)
	{
		return Widget->IsDesignTime() ? nullptr : Widget->GetGameInstance();
	}
}

UTownStorageSlotsWdgt::UTownStorageSlotsWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CategoryTabs = {
		{NSLOCTEXT("Town", "TabAll", "전체"), {}},
		{NSLOCTEXT("Town", "TabConsumable", "소모품"), {EItemCategory::Consumable}},
		{NSLOCTEXT("Town", "TabMaterial", "재료"), {EItemCategory::Material}},
		{NSLOCTEXT("Town", "TabByproduct", "부산물"), {EItemCategory::Byproduct}},
		{NSLOCTEXT("Town", "TabRecipe", "제작서"), {EItemCategory::Recipe}},
	};
}

void UTownStorageSlotsWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	BuildCategoryTabs();
	if (MoveToInventoryButton)
	{
		MoveToInventoryButton->OnClicked.AddUniqueDynamic(this, &UTownStorageSlotsWdgt::HandleMoveClicked);
	}
	if (UGameInstance* Game = GetRuntimeGameInstance(this))
	{
		if (UExpeditionSubsys* Expedition = Game->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownStorageSlotsWdgt::Refresh);
		}
	}
	Refresh();
}

void UTownStorageSlotsWdgt::NativeDestruct()
{
	if (UGameInstance* Game = GetRuntimeGameInstance(this))
	{
		if (UExpeditionSubsys* Expedition = Game->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownStorageSlotsWdgt::Refresh);
		}
	}
	if (MoveToInventoryButton)
	{
		MoveToInventoryButton->OnClicked.RemoveDynamic(this, &UTownStorageSlotsWdgt::HandleMoveClicked);
	}
	Super::NativeDestruct();
}

bool UTownStorageSlotsWdgt::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UInventorySlotDDO* Drag = Cast<UInventorySlotDDO>(InOperation);
	UGameInstance* Game = GetRuntimeGameInstance(this);
	UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Drag || Drag->bFromStorage || !Town)
	{
		return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	}
	Town->MoveCarriedToStorage(Drag->Section, Drag->Index);
	return true;
}

void UTownStorageSlotsWdgt::BuildCategoryTabs()
{
	if (bTabsBuilt || !CategoryTabContainer || !WidgetTree)
	{
		return;
	}
	bTabsBuilt = true;
	CategoryTabContainer->ClearChildren();
	TabButtons.Reset();
	for (const FTownItemCategoryTab& Tab : CategoryTabs)
	{
		UButton* Button = UTownItemGridWdgt::AddTabButton(WidgetTree, CategoryTabContainer, Tab.Label, CategoryTabFontSize, CategoryTabPadding);
		Button->OnClicked.AddUniqueDynamic(this, &UTownStorageSlotsWdgt::HandleTabClicked);
		TabButtons.Add(Button);
	}
	CategoryTabContainer->SetVisibility(TabButtons.Num() > 1 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	SelectedTab = 0;
	UpdateTabButtons();
}

void UTownStorageSlotsWdgt::UpdateTabButtons()
{
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		if (TabButtons[Index])
		{
			TabButtons[Index]->SetIsEnabled(Index != SelectedTab);
		}
	}
}

void UTownStorageSlotsWdgt::HandleTabClicked()
{
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		if (TabButtons[Index] && (TabButtons[Index]->IsHovered() || TabButtons[Index]->HasKeyboardFocus()))
		{
			SelectedTab = Index;
			UpdateTabButtons();
			Refresh();
			return;
		}
	}
}

bool UTownStorageSlotsWdgt::PassesTab(const UItemDefinitionDA* Definition) const
{
	if (!CategoryTabs.IsValidIndex(SelectedTab) || CategoryTabs[SelectedTab].Categories.IsEmpty())
	{
		return true;
	}
	return Definition && CategoryTabs[SelectedTab].Categories.Contains(Definition->Category);
}

void UTownStorageSlotsWdgt::Refresh()
{
	UGameInstance* Game = GetRuntimeGameInstance(this);
	const UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;

	TArray<FItemStack> Shown;
	if (Town)
	{
		for (const FItemStack& Stack : Town->GetTownItems())
		{
			if (!Stack.IsEmpty() && PassesTab(UItemDefinitionDA::Resolve(Stack.ItemId)))
			{
				Shown.Add(Stack);
			}
		}
	}

	const int32 SlotCount = FMath::Max(Shown.Num(), MinSlotCount);
	if (SlotContainer && SlotWidgetClass)
	{
		while (SlotWidgets.Num() < SlotCount)
		{
			UInventorySlotWdgt* SlotWidget = CreateWidget<UInventorySlotWdgt>(this, SlotWidgetClass);
			if (!SlotWidget)
			{
				break;
			}
			SlotWidget->OnSlotClicked.AddUObject(this, &UTownStorageSlotsWdgt::HandleSlotClicked);
			SlotContainer->AddChild(SlotWidget);
			SlotWidgets.Add(SlotWidget);
		}
		while (SlotWidgets.Num() > SlotCount)
		{
			if (UInventorySlotWdgt* Removed = SlotWidgets.Pop())
			{
				Removed->RemoveFromParent();
			}
		}
	}

	if (SelectedItem.IsValid() && (!Town || Town->GetTownItemCount(SelectedItem) <= 0))
	{
		SelectedItem = FPrimaryAssetId();
	}
	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		const FItemStack Stack = Shown.IsValidIndex(Index) ? Shown[Index] : FItemStack();
		SlotWidgets[Index]->SetStorageSlot(Index, Stack);
		SlotWidgets[Index]->SetSelected(!Stack.IsEmpty() && Stack.ItemId == SelectedItem);
	}
	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(Shown.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	RefreshSelection();
}

void UTownStorageSlotsWdgt::HandleSlotClicked(UInventorySlotWdgt* ClickedSlot)
{
	SelectedItem = ClickedSlot && !ClickedSlot->GetStack().IsEmpty() ? ClickedSlot->GetStack().ItemId : FPrimaryAssetId();
	for (UInventorySlotWdgt* SlotWidget : SlotWidgets)
	{
		SlotWidget->SetSelected(SelectedItem.IsValid() && !SlotWidget->GetStack().IsEmpty() && SlotWidget->GetStack().ItemId == SelectedItem);
	}
	RefreshSelection();
}

void UTownStorageSlotsWdgt::RefreshSelection()
{
	UGameInstance* Game = GetRuntimeGameInstance(this);
	const UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
	const UItemDefinitionDA* Definition = SelectedItem.IsValid() ? UItemDefinitionDA::Resolve(SelectedItem) : nullptr;
	if (SelectedPanel)
	{
		SelectedPanel->SetVisibility(Definition ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (SelectedNameText)
	{
		SelectedNameText->SetText(Definition ? Definition->DisplayName : FText::GetEmpty());
	}
	if (SelectedDescriptionText)
	{
		SelectedDescriptionText->SetText(Definition ? Definition->Description : FText::GetEmpty());
	}
	if (SelectedInfoText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), FText::AsNumber(Town && Definition ? Town->GetTownItemCount(SelectedItem) : 0));
		Args.Add(TEXT("Price"), FText::AsNumber(Definition ? Definition->SellPrice : 0));
		SelectedInfoText->SetText(Definition ? FText::Format(SelectedInfoFormat, Args) : FText::GetEmpty());
	}
	if (MoveToInventoryButton)
	{
		const bool bConsumable = Definition && Definition->Category == EItemCategory::Consumable;
		MoveToInventoryButton->SetVisibility(bConsumable ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		MoveToInventoryButton->SetIsEnabled(bConsumable && Town && Town->CanUseTown());
	}
}

void UTownStorageSlotsWdgt::HandleMoveClicked()
{
	UGameInstance* Game = GetRuntimeGameInstance(this);
	UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
	const UItemDefinitionDA* Definition = SelectedItem.IsValid() ? UItemDefinitionDA::Resolve(SelectedItem) : nullptr;
	if (Town && Definition)
	{
		Town->MoveStorageToCarried(SelectedItem, Definition->MaxStack, EInventorySection::Backpack, INDEX_NONE);
	}
}
