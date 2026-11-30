#include "Subsystem/TownSubsys.h"

#include "Data/RecipeDefinitionDA.h"
#include "Data/ShopDefinitionDA.h"
#include "Subsystem/ExpeditionSubsys.h"

DEFINE_LOG_CATEGORY(LogTown);

namespace
{
	const TArray<FItemStack> EmptyItems;
}

void UTownSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Expedition = Collection.InitializeDependency<UExpeditionSubsys>();
}

UExpeditionSubsys* UTownSubsys::GetExpedition() const
{
	return Expedition;
}

bool UTownSubsys::CanUseTown() const
{
	return Expedition && Expedition->CanDepart();
}

const TArray<FItemStack>& UTownSubsys::GetTownItems() const
{
	return Expedition ? Expedition->GetTownState().TownItems : EmptyItems;
}

const TArray<FItemStack>& UTownSubsys::GetPreparedLoadout() const
{
	return Expedition ? Expedition->GetTownState().PreparedLoadout : EmptyItems;
}

// ---- 아래 본문은 T026 (Codex) ----

int32 UTownSubsys::AddTownItems(const TArray<FItemStack>& Items)
{
	return 0;
}

bool UTownSubsys::RemoveTownItem(FPrimaryAssetId ItemId, int32 Count)
{
	return false;
}

int32 UTownSubsys::GetTownItemCount(FPrimaryAssetId ItemId) const
{
	return 0;
}

bool UTownSubsys::IsRecipeUnlocked(FPrimaryAssetId RecipeId) const
{
	return false;
}

bool UTownSubsys::UnlockRecipe(FPrimaryAssetId RecipeId)
{
	return false;
}

bool UTownSubsys::IsRuneUnlocked(FPrimaryAssetId RuneId) const
{
	return false;
}

bool UTownSubsys::UnlockRune(FPrimaryAssetId RuneId)
{
	return false;
}

TArray<FPrimaryAssetId> UTownSubsys::GetVisibleRecipes() const
{
	return {};
}

ECraftBlockReason UTownSubsys::GetCraftBlockReason(FPrimaryAssetId RecipeId) const
{
	return ECraftBlockReason::InvalidRecipe;
}

bool UTownSubsys::Craft(FPrimaryAssetId RecipeId)
{
	return false;
}

int32 UTownSubsys::GetShopSpent(const UShopDefinitionDA* Shop) const
{
	return 0;
}

bool UTownSubsys::BuyItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count)
{
	return false;
}

int32 UTownSubsys::SellItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count)
{
	return 0;
}

int32 UTownSubsys::GetWeaponSellPrice(FGuid WeaponId) const
{
	return 0;
}

int32 UTownSubsys::GetArmorSellPrice(FGuid ArmorId) const
{
	return 0;
}

int32 UTownSubsys::GetRuneSellPrice(FPrimaryAssetId RuneId) const
{
	return 0;
}

int32 UTownSubsys::SellWeapon(const UShopDefinitionDA* Shop, FGuid WeaponId)
{
	return 0;
}

int32 UTownSubsys::SellArmor(const UShopDefinitionDA* Shop, FGuid ArmorId)
{
	return 0;
}

int32 UTownSubsys::SellRune(const UShopDefinitionDA* Shop, FPrimaryAssetId RuneId)
{
	return 0;
}

int32 UTownSubsys::GetLoadoutCapacity() const
{
	return 0;
}

int32 UTownSubsys::PrepareLoadoutItem(FPrimaryAssetId ItemId, int32 Count)
{
	return 0;
}

int32 UTownSubsys::UnprepareLoadoutSlot(int32 SlotIndex, int32 Count)
{
	return 0;
}
