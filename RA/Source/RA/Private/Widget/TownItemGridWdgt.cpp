#include "Widget/TownItemGridWdgt.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/WrapBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ShopDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/TownItemEntryWdgt.h"

UTownItemGridWdgt::UTownItemGridWdgt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CategoryTabs = {
		{NSLOCTEXT("Town", "TabAll", "전체"), {}},
		{NSLOCTEXT("Town", "TabConsumable", "소모품"), {EItemCategory::Consumable}},
		{NSLOCTEXT("Town", "TabMaterial", "재료"), {EItemCategory::Material}},
		{NSLOCTEXT("Town", "TabByproduct", "부산물"), {EItemCategory::Byproduct}},
		{NSLOCTEXT("Town", "TabRecipe", "제작서"), {EItemCategory::Recipe}},
	};
	SellAllCategories = {EItemCategory::Byproduct};
}

UButton* UTownItemGridWdgt::AddTabButton(UWidgetTree* Tree, UPanelWidget* Parent, const FText& Label, int32 FontSize, const FMargin& Padding, UTextBlock** OutText)
{
	if (!Tree || !Parent)
	{
		return nullptr;
	}
	UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(Label);
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Text->SetFont(Font);
	if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Button->AddChild(Text)))
	{
		ButtonSlot->SetPadding(Padding);
	}
	UPanelSlot* ParentSlot = Parent->AddChild(Button);
	if (UWrapBoxSlot* WrapSlot = Cast<UWrapBoxSlot>(ParentSlot))
	{
		WrapSlot->SetPadding(FMargin(2.f));
	}
	else if (UHorizontalBoxSlot* BoxSlot = Cast<UHorizontalBoxSlot>(ParentSlot))
	{
		BoxSlot->SetPadding(FMargin(2.f));
	}
	if (OutText)
	{
		*OutText = Text;
	}
	return Button;
}

void UTownItemGridWdgt::BuildCategoryTabs()
{
	if (bTabsBuilt || !CategoryTabContainer || !WidgetTree)
	{
		return;
	}
	bTabsBuilt = true;
	CategoryTabContainer->ClearChildren();
	TabButtons.Reset();
	VisibleTabs.Reset();

	const bool bSelling = Action == ETownItemAction::Sell;
	if (bShowCategoryTabs && Source == ETownItemSource::TownItems)
	{
		int32 FilteredTabCount = 0;
		TArray<int32> Candidates;
		for (int32 TabIndex = 0; TabIndex < CategoryTabs.Num(); ++TabIndex)
		{
			const FTownItemCategoryTab& Tab = CategoryTabs[TabIndex];
			if (Tab.Categories.IsEmpty())
			{
				if (!bSelling)
				{
					Candidates.Add(TabIndex);
				}
				continue;
			}
			const bool bOverlaps = CategoryFilter.IsEmpty() || Tab.Categories.ContainsByPredicate([this](EItemCategory Category)
			{
				return CategoryFilter.Contains(Category);
			});
			if (bOverlaps)
			{
				Candidates.Add(TabIndex);
				++FilteredTabCount;
			}
		}
		if (FilteredTabCount > 1)
		{
			VisibleTabs = MoveTemp(Candidates);
		}
	}

	for (const int32 TabIndex : VisibleTabs)
	{
		UButton* Button = AddTabButton(WidgetTree, CategoryTabContainer, CategoryTabs[TabIndex].Label, CategoryTabFontSize, CategoryTabPadding);
		Button->OnClicked.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleTabClicked);
		TabButtons.Add(Button);
	}

	if (bSelling && bShowSellAll && !SellAllCategories.IsEmpty() && Source == ETownItemSource::TownItems)
	{
		UTextBlock* Text = nullptr;
		SellAllButton = AddTabButton(WidgetTree, CategoryTabContainer, FText::GetEmpty(), CategoryTabFontSize, CategoryTabPadding, &Text);
		SellAllText = Text;
		SellAllButton->OnClicked.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleSellAllClicked);
	}
	CategoryTabContainer->SetVisibility(TabButtons.IsEmpty() && !SellAllButton ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	SelectedTab = 0;
}

bool UTownItemGridWdgt::PassesCategory(const UItemDefinitionDA* Definition) const
{
	if (!CategoryFilter.IsEmpty() && (!Definition || !CategoryFilter.Contains(Definition->Category)))
	{
		return false;
	}
	if (VisibleTabs.IsValidIndex(SelectedTab))
	{
		const TArray<EItemCategory>& TabCategories = CategoryTabs[VisibleTabs[SelectedTab]].Categories;
		if (!TabCategories.IsEmpty() && (!Definition || !TabCategories.Contains(Definition->Category)))
		{
			return false;
		}
	}
	return true;
}

int32 UTownItemGridWdgt::GetSellAllGold() const
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Town || !Shop || !Shop->bBuysItems)
	{
		return 0;
	}
	int64 Gold = 0;
	for (const FItemStack& Stack : Town->GetTownItems())
	{
		const UItemDefinitionDA* Definition = Stack.IsEmpty() ? nullptr : UItemDefinitionDA::Resolve(Stack.ItemId);
		if (Definition && SellAllCategories.Contains(Definition->Category) && Definition->SellPrice > 0)
		{
			Gold += static_cast<int64>(Definition->SellPrice) * Stack.Count;
		}
	}
	return static_cast<int32>(FMath::Min<int64>(Gold, MAX_int32));
}

void UTownItemGridWdgt::HandleTabClicked()
{
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		if (TabButtons[Index] && (TabButtons[Index]->IsHovered() || TabButtons[Index]->HasKeyboardFocus()))
		{
			SelectedTab = Index;
			Refresh();
			return;
		}
	}
}

void UTownItemGridWdgt::HandleSellAllClicked()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Town || !Town->CanUseTown() || !Shop)
	{
		return;
	}
	// 파는 동안 보관함이 바뀌므로 먼저 목록을 모은다
	TArray<FItemStack> ToSell;
	for (const FItemStack& Stack : Town->GetTownItems())
	{
		const UItemDefinitionDA* Definition = Stack.IsEmpty() ? nullptr : UItemDefinitionDA::Resolve(Stack.ItemId);
		if (Definition && SellAllCategories.Contains(Definition->Category) && Definition->SellPrice > 0)
		{
			ToSell.Add(Stack);
		}
	}
	for (const FItemStack& Stack : ToSell)
	{
		Town->SellItem(Shop, Stack.ItemId, Stack.Count);
	}
}

// ---- 아래 본문은 T027 (Codex) ----

void UTownItemGridWdgt::Refresh()
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	const bool bFromLoadout = Source == ETownItemSource::PreparedLoadout;
	const bool bCanUseTown = Town && Town->CanUseTown();
	const bool bSelling = Action == ETownItemAction::Sell;
	const bool bPreparing = Action == ETownItemAction::Prepare;
	const bool bUnpreparing = Action == ETownItemAction::Unprepare;
	FText Label;
	if (bSelling)
	{
		Label = SellLabel;
	}
	else if (bPreparing)
	{
		Label = PrepareLabel;
	}
	else if (bUnpreparing)
	{
		Label = UnprepareLabel;
	}

	if (!IsDesignTime())
	{
		BuildCategoryTabs();
	}
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		if (TabButtons[Index])
		{
			TabButtons[Index]->SetIsEnabled(Index != SelectedTab);
		}
	}
	if (SellAllButton)
	{
		const int32 Gold = GetSellAllGold();
		FFormatNamedArguments Args;
		Args.Add(TEXT("Gold"), FText::AsNumber(Gold));
		SellAllText->SetText(FText::Format(SellAllFormat, Args));
		SellAllButton->SetIsEnabled(bCanUseTown && Gold > 0);
	}

	int32 RowCount = 0;
	if (Town && EntryContainer && EntryClass)
	{
		const TArray<FItemStack>& Stacks = bFromLoadout ? Town->GetPreparedLoadout() : Town->GetTownItems();
		for (int32 StackIndex = 0; StackIndex < Stacks.Num(); ++StackIndex)
		{
			const FItemStack& Stack = Stacks[StackIndex];
			if (Stack.IsEmpty())
			{
				continue;
			}

			const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(Stack.ItemId);
			if (!PassesCategory(Definition))
			{
				continue;
			}

			if (RowCount == Entries.Num())
			{
				UTownItemEntryWdgt* Entry = CreateWidget<UTownItemEntryWdgt>(this, EntryClass);
				if (!Entry || !EntryContainer->AddChild(Entry))
				{
					break;
				}
				Entry->OnActionClicked.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleEntryAction);
				Entries.Add(Entry);
			}

			const int32 Price = bSelling && Definition ? Definition->SellPrice : 0;
			const bool bCanSell = bSelling && !bFromLoadout && Shop && Shop->bBuysItems && Price > 0;
			const bool bCanPrepare = bPreparing && !bFromLoadout && Definition && Definition->Category == EItemCategory::Consumable;
			const bool bCanUnprepare = bUnpreparing && bFromLoadout;
			UTownItemEntryWdgt* Entry = Entries[RowCount++];
			Entry->SetEntry(StackIndex, Stack, Definition, Price);
			Entry->SetAction(bPreparing && !bCanPrepare ? FText::GetEmpty() : Label, bCanUseTown && (bCanSell || bCanPrepare || bCanUnprepare));
		}
	}

	while (Entries.Num() > RowCount)
	{
		UTownItemEntryWdgt* Entry = Entries.Pop();
		Entry->OnActionClicked.RemoveDynamic(this, &UTownItemGridWdgt::HandleEntryAction);
		Entry->RemoveFromParent();
	}
	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(RowCount == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountValue)
	{
		CountValue->SetText(FText::AsNumber(RowCount));
	}
}

void UTownItemGridWdgt::SetShop(const UShopDefinitionDA* InShop)
{
	if (Shop != InShop)
	{
		Shop = InShop;
		Refresh();
	}
}

void UTownItemGridWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownItemGridWdgt::HandleTownStateChanged);
		}
	}
	Refresh();
}

void UTownItemGridWdgt::NativeDestruct()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownItemGridWdgt::HandleTownStateChanged);
		}
	}
	Super::NativeDestruct();
}

void UTownItemGridWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownItemGridWdgt::HandleEntryAction(int32 EntryIndex)
{
	const UGameInstance* GameInstance = GetGameInstance();
	UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Town || !Town->CanUseTown())
	{
		return;
	}

	const bool bFromLoadout = Source == ETownItemSource::PreparedLoadout;
	const TArray<FItemStack>& Stacks = bFromLoadout ? Town->GetPreparedLoadout() : Town->GetTownItems();
	if (!Stacks.IsValidIndex(EntryIndex) || Stacks[EntryIndex].IsEmpty())
	{
		return;
	}

	switch (Action)
	{
	case ETownItemAction::Sell:
		if (!bFromLoadout && Shop)
		{
			Town->SellItem(Shop, Stacks[EntryIndex].ItemId, 1);
		}
		break;
	case ETownItemAction::Prepare:
		if (!bFromLoadout)
		{
			Town->PrepareLoadoutItem(Stacks[EntryIndex].ItemId, 1);
		}
		break;
	case ETownItemAction::Unprepare:
		if (bFromLoadout)
		{
			Town->UnprepareLoadoutSlot(EntryIndex, 1);
		}
		break;
	default:
		break;
	}
}
