#include "Data/ItemDefinitionDA.h"

#include "Abilities/GameplayAbility.h"
#include "Engine/AssetManager.h"
#include "RA.h"

FPrimaryAssetId UItemDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Item"), GetFName());
}

bool UItemDefinitionDA::IsUsableConsumable() const
{
	return Category == EItemCategory::Consumable && UseAbility != nullptr;
}

UItemDefinitionDA* UItemDefinitionDA::Resolve(const FPrimaryAssetId& ItemId)
{
	if (!ItemId.IsValid())
	{
		return nullptr;
	}

	const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(ItemId);
	UItemDefinitionDA* Definition = Path.IsValid() ? Cast<UItemDefinitionDA>(Path.TryLoad()) : nullptr;
	if (!Definition)
	{
		UE_LOG(LogRA, Warning, TEXT("[Inventory] Missing item definition: %s"), *ItemId.ToString());
	}
	return Definition;
}
