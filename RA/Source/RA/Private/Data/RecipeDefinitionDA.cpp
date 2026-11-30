#include "Data/RecipeDefinitionDA.h"

#include "Data/ArmorDefinitionDA.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/Texture2D.h"

namespace
{
	template <typename DefinitionType>
	const DefinitionType* LoadRecipeOutput(const FPrimaryAssetId& OutputId)
	{
		const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(OutputId);
		return Path.IsValid() ? Cast<DefinitionType>(Path.TryLoad()) : nullptr;
	}
}

FPrimaryAssetId URecipeDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("Recipe")), GetFName());
}

URecipeDefinitionDA* URecipeDefinitionDA::Resolve(const FPrimaryAssetId& RecipeId)
{
	if (!RecipeId.IsValid())
	{
		return nullptr;
	}

	const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(RecipeId);
	return Path.IsValid() ? Cast<URecipeDefinitionDA>(Path.TryLoad()) : nullptr;
}

TArray<FPrimaryAssetId> URecipeDefinitionDA::GetAllRecipeIds()
{
	TArray<FPrimaryAssetId> RecipeIds;
	UAssetManager::Get().GetPrimaryAssetIdList(FPrimaryAssetType(TEXT("Recipe")), RecipeIds);

	TMap<FPrimaryAssetId, int32> SortOrders;
	for (const FPrimaryAssetId& RecipeId : RecipeIds)
	{
		if (const URecipeDefinitionDA* Recipe = Resolve(RecipeId))
		{
			SortOrders.Add(RecipeId, Recipe->SortOrder);
		}
	}

	RecipeIds.Sort([&SortOrders](const FPrimaryAssetId& A, const FPrimaryAssetId& B)
	{
		const int32 OrderA = SortOrders.FindRef(A);
		const int32 OrderB = SortOrders.FindRef(B);
		return OrderA == OrderB ? A.PrimaryAssetName.LexicalLess(B.PrimaryAssetName) : OrderA < OrderB;
	});
	return RecipeIds;
}

URecipeDefinitionDA* URecipeDefinitionDA::FindRecipeForOutput(ERecipeOutputType Type, const FPrimaryAssetId& OutputId, EEquipmentGrade Grade)
{
	if (!OutputId.IsValid())
	{
		return nullptr;
	}

	for (const FPrimaryAssetId& RecipeId : GetAllRecipeIds())
	{
		URecipeDefinitionDA* Recipe = Resolve(RecipeId);
		if (Recipe && Recipe->OutputType == Type && Recipe->OutputId == OutputId
			&& (Type == ERecipeOutputType::Rune || Recipe->OutputGrade == Grade))
		{
			return Recipe;
		}
	}
	return nullptr;
}

int32 URecipeDefinitionDA::GetCraftValue() const
{
	int64 Value = FMath::Max(0, GoldCost);
	for (const FItemStack& Material : Materials)
	{
		if (!Material.IsEmpty())
		{
			const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(Material.ItemId);
			if (Item && Item->BuyPrice > 0)
			{
				Value += static_cast<int64>(Item->BuyPrice) * Material.Count;
				if (Value >= MAX_int32)
				{
					return MAX_int32;
				}
			}
		}
	}
	return static_cast<int32>(Value);
}

FText URecipeDefinitionDA::GetDisplayNameSafe() const
{
	if (!DisplayName.IsEmpty())
	{
		return DisplayName;
	}

	FText OutputName;
	switch (OutputType)
	{
	case ERecipeOutputType::Weapon:
		if (const UWeaponDefinitionDA* Weapon = LoadRecipeOutput<UWeaponDefinitionDA>(OutputId))
		{
			OutputName = Weapon->DisplayName;
		}
		break;
	case ERecipeOutputType::Armor:
		if (const UArmorDefinitionDA* Armor = UArmorDefinitionDA::Resolve(OutputId))
		{
			OutputName = Armor->DisplayName;
		}
		break;
	case ERecipeOutputType::Rune:
		if (const URuneDefinitionDA* Rune = LoadRecipeOutput<URuneDefinitionDA>(OutputId))
		{
			OutputName = Rune->DisplayName;
		}
		break;
	}

	const FName FallbackName = OutputId.IsValid() ? OutputId.PrimaryAssetName : GetFName();
	return OutputName.IsEmpty() ? FText::FromName(FallbackName) : OutputName;
}

UTexture2D* URecipeDefinitionDA::GetIconSafe() const
{
	if (Icon)
	{
		return Icon.Get();
	}

	switch (OutputType)
	{
	case ERecipeOutputType::Weapon:
		if (const UWeaponDefinitionDA* Weapon = LoadRecipeOutput<UWeaponDefinitionDA>(OutputId))
		{
			return Weapon->Icon.Get();
		}
		break;
	case ERecipeOutputType::Armor:
		if (const UArmorDefinitionDA* Armor = UArmorDefinitionDA::Resolve(OutputId))
		{
			return Armor->Icon.Get();
		}
		break;
	case ERecipeOutputType::Rune:
		if (const URuneDefinitionDA* Rune = LoadRecipeOutput<URuneDefinitionDA>(OutputId))
		{
			return Rune->Icon.LoadSynchronous();
		}
		break;
	}
	return nullptr;
}
