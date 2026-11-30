#include "Data/RecipeDefinitionDA.h"

FPrimaryAssetId URecipeDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("Recipe")), GetFName());
}

// ---- 아래 본문은 T026 (Codex) ----

URecipeDefinitionDA* URecipeDefinitionDA::Resolve(const FPrimaryAssetId& RecipeId)
{
	return nullptr;
}

TArray<FPrimaryAssetId> URecipeDefinitionDA::GetAllRecipeIds()
{
	return {};
}

URecipeDefinitionDA* URecipeDefinitionDA::FindRecipeForOutput(ERecipeOutputType Type, const FPrimaryAssetId& OutputId, EEquipmentGrade Grade)
{
	return nullptr;
}

int32 URecipeDefinitionDA::GetCraftValue() const
{
	return GoldCost;
}

FText URecipeDefinitionDA::GetDisplayNameSafe() const
{
	return DisplayName;
}

UTexture2D* URecipeDefinitionDA::GetIconSafe() const
{
	return Icon;
}
