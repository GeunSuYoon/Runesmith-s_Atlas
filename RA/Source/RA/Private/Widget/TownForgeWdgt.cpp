#include "Widget/TownForgeWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/RecipeDefinitionDA.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/TownRecipeEntryWdgt.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownForgeWdgt::RefreshFacility()
{
	const UExpeditionSubsys* Expedition = GetExpeditionSubsys();
	const UTownSubsys* Town = GetTownSubsys();
	RecipeIds = Town ? Town->GetVisibleRecipes() : TArray<FPrimaryAssetId>();

	if (GoldValue)
	{
		GoldValue->SetText(FText::AsNumber(Expedition ? Expedition->GetTownState().Gold : 0));
	}
	if (EmptyNotice)
	{
		EmptyNotice->SetVisibility(RecipeIds.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	while (Entries.Num() > RecipeIds.Num())
	{
		Entries.Last()->RemoveFromParent();
		Entries.Pop();
	}
	if (!RecipeList || !Town)
	{
		return;
	}

	while (EntryClass && Entries.Num() < RecipeIds.Num())
	{
		UTownRecipeEntryWdgt* Entry = CreateWidget<UTownRecipeEntryWdgt>(this, EntryClass);
		if (!Entry || !RecipeList->AddChild(Entry))
		{
			break;
		}
		Entry->OnCraftClicked.AddUniqueDynamic(this, &UTownForgeWdgt::HandleCraftClicked);
		Entries.Add(Entry);
	}

	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const FPrimaryAssetId& RecipeId = RecipeIds[Index];
		const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
		TArray<int32> MaterialHave;
		if (Recipe)
		{
			MaterialHave.Reserve(Recipe->Materials.Num());
			for (const FItemStack& Material : Recipe->Materials)
			{
				MaterialHave.Add(Town->GetTownItemCount(Material.ItemId));
			}
		}

		const ECraftBlockReason Reason = Recipe ? Town->GetCraftBlockReason(RecipeId) : ECraftBlockReason::InvalidRecipe;
		Entries[Index]->SetEntry(Index, Recipe, Reason, MaterialHave);
	}
}

void UTownForgeWdgt::HandleCraftClicked(int32 EntryIndex)
{
	UTownSubsys* Town = GetTownSubsys();
	if (!Town || !RecipeIds.IsValidIndex(EntryIndex))
	{
		return;
	}

	// Craft can broadcast a town change and refresh RecipeIds before it returns.
	const FPrimaryAssetId RecipeId = RecipeIds[EntryIndex];
	if (Town->Craft(RecipeId))
	{
		OnCrafted(RecipeId);
	}
}
