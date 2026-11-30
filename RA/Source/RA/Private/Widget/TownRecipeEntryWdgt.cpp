#include "Widget/TownRecipeEntryWdgt.h"

#include "Data/RecipeDefinitionDA.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownRecipeEntryWdgt::SetEntry(int32 InIndex, const URecipeDefinitionDA* Recipe, ECraftBlockReason Reason, const TArray<int32>& MaterialHave)
{
	EntryIndex = InIndex;
}

void UTownRecipeEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownRecipeEntryWdgt::HandleCraftClicked()
{
}
