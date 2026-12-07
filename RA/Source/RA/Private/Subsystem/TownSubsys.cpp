#include "Subsystem/TownSubsys.h"

#include "Data/ArmorDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/RecipeDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/RuneUnlockRow.h"
#include "Data/ShopDefinitionDA.h"
#include "Data/TownDS.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Subsystem/ExpeditionSubsys.h"

DEFINE_LOG_CATEGORY(LogTown);

namespace
{
	const TArray<FItemStack> EmptyItems;
	const FPrimaryAssetType RuneAssetType(TEXT("Rune"));

#if !UE_BUILD_SHIPPING
	// 관문 확인용 개발 명령(M2-7). 본편 시험 지급(bGrantTestItems)을 켜지 않고 거점에서만 넣는다.
	UTownSubsys* GetTownSubsystemForCommand(UWorld* World)
	{
		UTownSubsys* Town = UGameInstance::GetSubsystem<UTownSubsys>(World ? World->GetGameInstance() : nullptr);
		if (!Town || !Town->CanUseTown())
		{
			UE_LOG(LogTown, Warning, TEXT("거점에서만 쓸 수 있습니다(출정 중·정산 대기 중 불가)."));
			return nullptr;
		}
		return Town;
	}

	FAutoConsoleCommandWithWorldAndArgs GiveTownItemCommand(
		TEXT("RA.GiveTownItem"),
		TEXT("RA.GiveTownItem <아이템 에셋 이름 또는 Item:이름> [개수=1] — 창고에 넣는다(제작서는 들어오며 해금)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UTownSubsys* Town = GetTownSubsystemForCommand(World);
			if (!Town || Args.IsEmpty())
			{
				return;
			}

			FPrimaryAssetId ItemId = FPrimaryAssetId::FromString(Args[0]);
			if (!ItemId.IsValid())
			{
				ItemId = FPrimaryAssetId(TEXT("Item"), FName(*Args[0]));
			}
			if (!UItemDefinitionDA::Resolve(ItemId))
			{
				UE_LOG(LogTown, Warning, TEXT("아이템을 찾지 못했습니다: %s"), *ItemId.ToString());
				return;
			}

			const int32 Count = Args.IsValidIndex(1) ? FMath::Max(1, FCString::Atoi(*Args[1])) : 1;
			const int32 Unlocked = Town->AddTownItems({{ItemId, Count}});
			UE_LOG(LogTown, Log, TEXT("[Dev] %s × %d 지급, 해금된 제작식 %d"), *ItemId.ToString(), Count, Unlocked);
		}));

	FAutoConsoleCommandWithWorldAndArgs GiveGoldCommand(
		TEXT("RA.GiveGold"),
		TEXT("RA.GiveGold <골드> — 거점 골드를 더한다(음수면 뺀다, 0 아래로는 내려가지 않음)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UTownSubsys* Town = GetTownSubsystemForCommand(World);
			UExpeditionSubsys* Expedition = Town ? World->GetGameInstance()->GetSubsystem<UExpeditionSubsys>() : nullptr;
			if (!Expedition || Args.IsEmpty())
			{
				return;
			}

			FTownState& State = Expedition->GetMutableTownState();
			State.Gold = FMath::Max(0, State.Gold + FCString::Atoi(*Args[0]));
			UE_LOG(LogTown, Log, TEXT("[Dev] 골드 = %d"), State.Gold);
			Expedition->NotifyTownStateChanged();
		}));
#endif

	bool TryUnlockRune(FTownState& State, const FPrimaryAssetId& RuneId)
	{
		if (!RuneId.IsValid() || RuneId.PrimaryAssetType != RuneAssetType || State.UnlockedRunes.Contains(RuneId))
		{
			return false;
		}

		State.UnlockedRunes.Add(RuneId);
		State.RuneUnlockProgress.Remove(RuneId);
		UE_LOG(LogTown, Log, TEXT("Unlocked rune %s."), *RuneId.ToString());
		return true;
	}

	int32 CountItems(const TArray<FItemStack>& Items, const FPrimaryAssetId& ItemId)
	{
		int64 Total = 0;
		for (const FItemStack& Stack : Items)
		{
			if (Stack.ItemId == ItemId && !Stack.IsEmpty())
			{
				Total += Stack.Count;
			}
		}
		return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
	}

	void AddStorageStack(TArray<FItemStack>& Items, const FPrimaryAssetId& ItemId, int32 Count)
	{
		FItemStack* Stack = Items.FindByPredicate([&ItemId](const FItemStack& Entry)
		{
			return Entry.ItemId == ItemId && !Entry.IsEmpty();
		});
		if (Stack)
		{
			Stack->Count += Count;
		}
		else
		{
			Items.Add({ItemId, Count});
		}
	}

	void RemoveStorageItems(TArray<FItemStack>& Items, const FPrimaryAssetId& ItemId, int32 Count)
	{
		for (int32 Index = 0; Index < Items.Num() && Count > 0;)
		{
			FItemStack& Stack = Items[Index];
			if (Stack.ItemId != ItemId || Stack.IsEmpty())
			{
				++Index;
				continue;
			}

			const int32 Removed = FMath::Min(Stack.Count, Count);
			Count -= Removed;
			Stack.Count -= Removed;
			if (Stack.Count == 0)
			{
				Items.RemoveAt(Index);
			}
			else
			{
				++Index;
			}
		}
	}

	// Shared by direct grants and purchases so each public operation broadcasts after all its changes.
	bool GrantTownStack(FTownState& State, const FItemStack& Stack, int32& OutUnlocked)
	{
		OutUnlocked = 0;
		if (Stack.IsEmpty())
		{
			return false;
		}

		TArray<FPrimaryAssetId> NewUnlocks;
		if (const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(Stack.ItemId))
		{
			for (const FPrimaryAssetId& RecipeId : Item->UnlockRecipes)
			{
				if (State.UnlockedRecipes.Contains(RecipeId))
				{
					continue;
				}

				const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
				if (Recipe && !Recipe->bUnlockedByDefault)
				{
					NewUnlocks.AddUnique(RecipeId);
				}
			}
		}

		const int32 ToStore = Stack.Count - (NewUnlocks.IsEmpty() ? 0 : 1);
		if (ToStore > MAX_int32 - CountItems(State.TownItems, Stack.ItemId))
		{
			return false;
		}

		State.UnlockedRecipes.Append(NewUnlocks);
		if (ToStore > 0)
		{
			AddStorageStack(State.TownItems, Stack.ItemId, ToStore);
		}

		OutUnlocked = NewUnlocks.Num();
		return true;
	}

	bool HasValidCraftOutput(const URecipeDefinitionDA& Recipe)
	{
		if (!Recipe.OutputId.IsValid())
		{
			return false;
		}

		const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(Recipe.OutputId);
		const UObject* Output = Path.IsValid() ? Path.TryLoad() : nullptr;
		if (Recipe.OutputType == ERecipeOutputType::Rune)
		{
			return Cast<URuneDefinitionDA>(Output) != nullptr;
		}

		if (!StaticEnum<EEquipmentGrade>()->IsValidEnumValue(static_cast<int64>(Recipe.OutputGrade)))
		{
			return false;
		}

		switch (Recipe.OutputType)
		{
		case ERecipeOutputType::Weapon:
			return Cast<UWeaponDefinitionDA>(Output) != nullptr;
		case ERecipeOutputType::Armor:
			return Cast<UArmorDefinitionDA>(Output) != nullptr;
		default:
			return false;
		}
	}

	int32 GetOutputSellPrice(ERecipeOutputType Type, const FPrimaryAssetId& Id, EEquipmentGrade Grade)
	{
		const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::FindRecipeForOutput(Type, Id, Grade);
		if (!Recipe)
		{
			return 0;
		}

		const float Ratio = FMath::Clamp(GetDefault<UTownDS>()->EquipmentSellRatio, 0.0f, 1.0f);
		const double Price = Recipe->GetCraftValue() * Ratio;
		return FMath::FloorToInt32(FMath::Min(Price, static_cast<double>(MAX_int32)));
	}

	bool CanReceiveGold(const FTownState& State, int64 Gold)
	{
		return Gold > 0 && Gold <= MAX_int32 && static_cast<int64>(State.Gold) + Gold <= MAX_int32;
	}
}

void UTownSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Expedition = Collection.InitializeDependency<UExpeditionSubsys>();
	if (Expedition)
	{
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownSubsys::HandleTownStateChanged);
	}

#if !UE_BUILD_SHIPPING
	// 개발용 시험 아이템: 새 게임(보관함·해금 제작식·상점 지출이 모두 빈 상태)일 때만 보통 경로로 넣는다.
	const UTownDS* TownSettings = GetDefault<UTownDS>();
	if (Expedition && TownSettings->bGrantTestItems)
	{
		const FTownState& State = Expedition->GetTownState();
		if (State.TownItems.IsEmpty() && State.UnlockedRecipes.IsEmpty() && State.ShopSpent.IsEmpty())
		{
			AddTownItems(TownSettings->TestTownItems);
		}
	}
#endif
}

void UTownSubsys::Deinitialize()
{
	if (Expedition)
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownSubsys::HandleTownStateChanged);
	}
	Super::Deinitialize();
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

int32 UTownSubsys::AddTownItems(const TArray<FItemStack>& Items)
{
	if (!Expedition)
	{
		return 0;
	}

	FTownState& State = Expedition->GetMutableTownState();
	// Callers can pass a ref returned by GetTownItems.
	const TArray<FItemStack> StorageCopy = &Items == &State.TownItems ? Items : TArray<FItemStack>();
	const TArray<FItemStack>& Source = &Items == &State.TownItems ? StorageCopy : Items;
	int32 GrantedStacks = 0;
	int32 UnlockedRecipes = 0;
	for (const FItemStack& Stack : Source)
	{
		int32 NewlyUnlocked = 0;
		if (GrantTownStack(State, Stack, NewlyUnlocked))
		{
			++GrantedStacks;
			UnlockedRecipes += NewlyUnlocked;
		}
	}

	if (GrantedStacks > 0)
	{
		UE_LOG(LogTown, Log, TEXT("Granted %d item stacks and unlocked %d recipes."), GrantedStacks, UnlockedRecipes);
		Expedition->NotifyTownStateChanged();
	}
	return UnlockedRecipes;
}

bool UTownSubsys::RemoveTownItem(FPrimaryAssetId ItemId, int32 Count)
{
	if (!CanUseTown() || Count <= 0 || GetTownItemCount(ItemId) < Count)
	{
		return false;
	}

	RemoveStorageItems(Expedition->GetMutableTownState().TownItems, ItemId, Count);
	UE_LOG(LogTown, Log, TEXT("Removed %d x %s from storage."), Count, *ItemId.ToString());
	Expedition->NotifyTownStateChanged();
	return true;
}

int32 UTownSubsys::GetTownItemCount(FPrimaryAssetId ItemId) const
{
	return CountItems(GetTownItems(), ItemId);
}

bool UTownSubsys::IsRecipeUnlocked(FPrimaryAssetId RecipeId) const
{
	if (Expedition && Expedition->GetTownState().UnlockedRecipes.Contains(RecipeId))
	{
		return true;
	}

	const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
	return Recipe && Recipe->bUnlockedByDefault;
}

bool UTownSubsys::UnlockRecipe(FPrimaryAssetId RecipeId)
{
	if (!Expedition || !URecipeDefinitionDA::Resolve(RecipeId) || IsRecipeUnlocked(RecipeId))
	{
		return false;
	}

	Expedition->GetMutableTownState().UnlockedRecipes.Add(RecipeId);
	UE_LOG(LogTown, Log, TEXT("Unlocked recipe %s."), *RecipeId.ToString());
	Expedition->NotifyTownStateChanged();
	return true;
}

bool UTownSubsys::IsRuneUnlocked(FPrimaryAssetId RuneId) const
{
	return RuneId.IsValid() && Expedition && Expedition->GetTownState().UnlockedRunes.Contains(RuneId);
}

bool UTownSubsys::UnlockRune(FPrimaryAssetId RuneId)
{
	if (!Expedition || !TryUnlockRune(Expedition->GetMutableTownState(), RuneId))
	{
		return false;
	}

	Expedition->NotifyTownStateChanged();
	return true;
}

TArray<FPrimaryAssetId> UTownSubsys::GetVisibleRecipes() const
{
	TArray<FPrimaryAssetId> Recipes = URecipeDefinitionDA::GetAllRecipeIds();
	Recipes.RemoveAll([this](const FPrimaryAssetId& RecipeId)
	{
		return !IsRecipeUnlocked(RecipeId);
	});
	return Recipes;
}

ECraftBlockReason UTownSubsys::GetCraftBlockReason(FPrimaryAssetId RecipeId) const
{
	if (!CanUseTown())
	{
		return ECraftBlockReason::TownBusy;
	}

	const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
	if (!Recipe || Recipe->GoldCost < 0 || !HasValidCraftOutput(*Recipe)
		|| Recipe->Materials.ContainsByPredicate([](const FItemStack& Material) { return Material.IsEmpty(); }))
	{
		return ECraftBlockReason::InvalidRecipe;
	}

	const FTownState& State = Expedition->GetTownState();
	if (!Recipe->bUnlockedByDefault && !State.UnlockedRecipes.Contains(RecipeId))
	{
		return ECraftBlockReason::RecipeLocked;
	}

	if (Recipe->OutputType == ERecipeOutputType::Rune && !IsRuneUnlocked(Recipe->OutputId))
	{
		return ECraftBlockReason::RuneLocked;
	}

	if (State.Gold < Recipe->GoldCost)
	{
		return ECraftBlockReason::NotEnoughGold;
	}

	TMap<FPrimaryAssetId, int64> RequiredCounts;
	for (const FItemStack& Material : Recipe->Materials)
	{
		const int64 Required = (RequiredCounts.FindOrAdd(Material.ItemId) += Material.Count);
		if (Required > GetTownItemCount(Material.ItemId))
		{
			return ECraftBlockReason::NotEnoughMaterials;
		}
	}
	return ECraftBlockReason::None;
}

bool UTownSubsys::Craft(FPrimaryAssetId RecipeId)
{
	if (GetCraftBlockReason(RecipeId) != ECraftBlockReason::None)
	{
		return false;
	}

	const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
	if (!Recipe)
	{
		return false;
	}

	FTownState& State = Expedition->GetMutableTownState();
	switch (Recipe->OutputType)
	{
	case ERecipeOutputType::Weapon:
	{
		FEquipmentGradeRow Grade;
		UEquipmentDS::FindGrade(Recipe->OutputGrade, Grade);

		FWeaponInstance Weapon;
		Weapon.Id = FGuid::NewGuid();
		Weapon.Weapon = Recipe->OutputId;
		Weapon.Grade = Recipe->OutputGrade;
		Weapon.PermanentRunes.SetNum(FMath::Max(0, Grade.PermanentSlots));
		State.OwnedWeapons.Add(MoveTemp(Weapon));
		break;
	}
	case ERecipeOutputType::Armor:
	{
		FArmorInstance Armor;
		Armor.Id = FGuid::NewGuid();
		Armor.Armor = Recipe->OutputId;
		Armor.Grade = Recipe->OutputGrade;
		State.OwnedArmors.Add(MoveTemp(Armor));
		break;
	}
	case ERecipeOutputType::Rune:
		State.OwnedRunes.Add(Recipe->OutputId);
		break;
	}

	State.Gold -= Recipe->GoldCost;
	for (const FItemStack& Material : Recipe->Materials)
	{
		RemoveStorageItems(State.TownItems, Material.ItemId, Material.Count);
	}

	UE_LOG(LogTown, Log, TEXT("Crafted %s."), *RecipeId.ToString());
	Expedition->NotifyTownStateChanged();
	return true;
}

int32 UTownSubsys::GetOwnedCraftOutputCount(FPrimaryAssetId RecipeId) const
{
	const URecipeDefinitionDA* Recipe = URecipeDefinitionDA::Resolve(RecipeId);
	if (!Recipe || !Expedition)
	{
		return 0;
	}

	const FTownState& State = Expedition->GetTownState();
	int32 Count = 0;
	switch (Recipe->OutputType)
	{
	case ERecipeOutputType::Weapon:
		for (const FWeaponInstance& Weapon : State.OwnedWeapons)
		{
			Count += Weapon.Weapon == Recipe->OutputId && Weapon.Grade == Recipe->OutputGrade ? 1 : 0;
		}
		break;
	case ERecipeOutputType::Armor:
		for (const FArmorInstance& Armor : State.OwnedArmors)
		{
			Count += Armor.Armor == Recipe->OutputId && Armor.Grade == Recipe->OutputGrade ? 1 : 0;
		}
		break;
	case ERecipeOutputType::Rune:
		for (const FPrimaryAssetId& RuneId : State.OwnedRunes)
		{
			Count += RuneId == Recipe->OutputId ? 1 : 0;
		}
		for (const FWeaponInstance& Weapon : State.OwnedWeapons)
		{
			for (const FPrimaryAssetId& RuneId : Weapon.PermanentRunes)
			{
				Count += RuneId == Recipe->OutputId ? 1 : 0;
			}
		}
		break;
	}
	return Count;
}

int32 UTownSubsys::GetShopSpent(const UShopDefinitionDA* Shop) const
{
	return Expedition && Shop ? Expedition->GetTownState().ShopSpent.FindRef(Shop->GetPrimaryAssetId()) : 0;
}

bool UTownSubsys::BuyItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count)
{
	if (!CanUseTown() || !Shop || Count <= 0)
	{
		return false;
	}

	const int32 Spent = GetShopSpent(Shop);
	if (!Shop->Entries.ContainsByPredicate([&ItemId, Spent](const FShopEntry& Entry)
	{
		return Entry.ItemId == ItemId && UShopDefinitionDA::IsEntryUnlocked(Entry, Spent);
	}))
	{
		return false;
	}

	const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(ItemId);
	if (!Item || Item->BuyPrice <= 0)
	{
		return false;
	}

	FTownState& State = Expedition->GetMutableTownState();
	const int64 Cost = static_cast<int64>(Item->BuyPrice) * Count;
	if (Cost > State.Gold)
	{
		return false;
	}

	int32 NewlyUnlocked = 0;
	if (!GrantTownStack(State, {ItemId, Count}, NewlyUnlocked))
	{
		return false;
	}

	State.Gold -= static_cast<int32>(Cost);
	State.ShopSpent.FindOrAdd(Shop->GetPrimaryAssetId()) = static_cast<int32>(FMath::Min<int64>(Spent + Cost, MAX_int32));
	UE_LOG(LogTown, Log, TEXT("Bought %d x %s from %s for %d gold and unlocked %d recipes."),
		Count, *ItemId.ToString(), *Shop->GetName(), static_cast<int32>(Cost), NewlyUnlocked);
	Expedition->NotifyTownStateChanged();
	return true;
}

int32 UTownSubsys::SellItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count)
{
	if (!CanUseTown() || !Shop || !Shop->bBuysItems || Count <= 0 || GetTownItemCount(ItemId) < Count)
	{
		return 0;
	}

	const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(ItemId);
	FTownState& State = Expedition->GetMutableTownState();
	const int64 Proceeds = Item ? static_cast<int64>(Item->SellPrice) * Count : 0;
	if (!CanReceiveGold(State, Proceeds))
	{
		return 0;
	}

	RemoveStorageItems(State.TownItems, ItemId, Count);
	const int32 Price = static_cast<int32>(Proceeds);
	State.Gold += Price;
	UE_LOG(LogTown, Log, TEXT("Sold %d x %s for %d gold."), Count, *ItemId.ToString(), Price);
	Expedition->NotifyTownStateChanged();
	return Price;
}

int32 UTownSubsys::GetWeaponSellPrice(FGuid WeaponId) const
{
	if (!Expedition || !WeaponId.IsValid())
	{
		return 0;
	}

	const FWeaponInstance* Weapon = Expedition->GetTownState().OwnedWeapons.FindByPredicate(
		[WeaponId](const FWeaponInstance& Entry) { return Entry.Id == WeaponId; });
	return Weapon ? GetOutputSellPrice(ERecipeOutputType::Weapon, Weapon->Weapon, Weapon->Grade) : 0;
}

int32 UTownSubsys::GetArmorSellPrice(FGuid ArmorId) const
{
	if (!Expedition || !ArmorId.IsValid())
	{
		return 0;
	}

	const FArmorInstance* Armor = Expedition->GetTownState().OwnedArmors.FindByPredicate(
		[ArmorId](const FArmorInstance& Entry) { return Entry.Id == ArmorId; });
	return Armor ? GetOutputSellPrice(ERecipeOutputType::Armor, Armor->Armor, Armor->Grade) : 0;
}

int32 UTownSubsys::GetRuneSellPrice(FPrimaryAssetId RuneId) const
{
	return GetOutputSellPrice(ERecipeOutputType::Rune, RuneId, EEquipmentGrade::Common);
}

int32 UTownSubsys::SellWeapon(const UShopDefinitionDA* Shop, FGuid WeaponId)
{
	if (!CanUseTown() || !Shop || !Shop->bBuysEquipment || !WeaponId.IsValid())
	{
		return 0;
	}

	FTownState& State = Expedition->GetMutableTownState();
	if (State.EquippedWeaponId == WeaponId)
	{
		return 0;
	}

	const int32 Index = State.OwnedWeapons.IndexOfByPredicate(
		[WeaponId](const FWeaponInstance& Entry) { return Entry.Id == WeaponId; });
	if (Index == INDEX_NONE)
	{
		return 0;
	}

	const FWeaponInstance& Weapon = State.OwnedWeapons[Index];
	const int32 Price = GetOutputSellPrice(ERecipeOutputType::Weapon, Weapon.Weapon, Weapon.Grade);
	if (!CanReceiveGold(State, Price))
	{
		return 0;
	}

	for (const FPrimaryAssetId& RuneId : Weapon.PermanentRunes)
	{
		if (RuneId.IsValid())
		{
			State.OwnedRunes.Add(RuneId);
		}
	}
	State.OwnedWeapons.RemoveAt(Index);
	State.Gold += Price;
	UE_LOG(LogTown, Log, TEXT("Sold weapon %s for %d gold."), *WeaponId.ToString(), Price);
	Expedition->NotifyTownStateChanged();
	return Price;
}

int32 UTownSubsys::SellArmor(const UShopDefinitionDA* Shop, FGuid ArmorId)
{
	if (!CanUseTown() || !Shop || !Shop->bBuysEquipment || !ArmorId.IsValid())
	{
		return 0;
	}

	FTownState& State = Expedition->GetMutableTownState();
	if (State.EquippedArmorId == ArmorId)
	{
		return 0;
	}

	const int32 Index = State.OwnedArmors.IndexOfByPredicate(
		[ArmorId](const FArmorInstance& Entry) { return Entry.Id == ArmorId; });
	if (Index == INDEX_NONE)
	{
		return 0;
	}

	const FArmorInstance& Armor = State.OwnedArmors[Index];
	const int32 Price = GetOutputSellPrice(ERecipeOutputType::Armor, Armor.Armor, Armor.Grade);
	if (!CanReceiveGold(State, Price))
	{
		return 0;
	}

	State.OwnedArmors.RemoveAt(Index);
	State.Gold += Price;
	UE_LOG(LogTown, Log, TEXT("Sold armor %s for %d gold."), *ArmorId.ToString(), Price);
	Expedition->NotifyTownStateChanged();
	return Price;
}

int32 UTownSubsys::SellRune(const UShopDefinitionDA* Shop, FPrimaryAssetId RuneId)
{
	if (!CanUseTown() || !Shop || !Shop->bBuysEquipment || !RuneId.IsValid())
	{
		return 0;
	}

	FTownState& State = Expedition->GetMutableTownState();
	const int32 Index = State.OwnedRunes.IndexOfByKey(RuneId);
	if (Index == INDEX_NONE)
	{
		return 0;
	}

	const int32 Price = GetRuneSellPrice(RuneId);
	if (!CanReceiveGold(State, Price))
	{
		return 0;
	}

	State.OwnedRunes.RemoveAt(Index);
	State.Gold += Price;
	UE_LOG(LogTown, Log, TEXT("Sold rune %s for %d gold."), *RuneId.ToString(), Price);
	Expedition->NotifyTownStateChanged();
	return Price;
}

namespace
{
	const FArmorGradeEffect* FindEquippedArmorEffect(const UExpeditionSubsys* Expedition)
	{
		FArmorInstance Armor;
		if (!Expedition || !Expedition->GetEquippedArmor(Armor))
		{
			return nullptr;
		}
		const UArmorDefinitionDA* Definition = UArmorDefinitionDA::Resolve(Armor.Armor);
		return Definition ? Definition->FindGradeEffect(Armor.Grade) : nullptr;
	}

	TArray<FItemStack>* GetCarriedSection(FInventorySnapshot& Carried, EInventorySection Section)
	{
		switch (Section)
		{
		case EInventorySection::Backpack: return &Carried.Backpack;
		case EInventorySection::SafePouch: return &Carried.SafePouch;
		case EInventorySection::QuickSlot: return &Carried.QuickSlots;
		default: return nullptr;
		}
	}

	int32 CountCarried(const FInventorySnapshot& Carried, const FPrimaryAssetId& ItemId)
	{
		return CountItems(Carried.Backpack, ItemId) + CountItems(Carried.SafePouch, ItemId) + CountItems(Carried.QuickSlots, ItemId);
	}

	int32 AllowedCarried(const FInventorySnapshot& Carried, const UItemDefinitionDA& Item, const FPrimaryAssetId& ItemId, int32 Count)
	{
		if (Item.MaxPerExpedition <= 0)
		{
			return Count;
		}
		return FMath::Clamp(Item.MaxPerExpedition - CountCarried(Carried, ItemId), 0, Count);
	}

	/** 빈 칸이거나 같은 아이템 칸에 MaxStack까지 넣는다. 넣은 개수 */
	int32 PutInSlot(FItemStack& Slot, const UItemDefinitionDA& Item, const FPrimaryAssetId& ItemId, int32 Count)
	{
		if (Count <= 0 || Item.MaxStack <= 0 || (!Slot.IsEmpty() && Slot.ItemId != ItemId))
		{
			return 0;
		}
		const int32 Held = Slot.IsEmpty() ? 0 : Slot.Count;
		const int32 Added = FMath::Min(Count, Item.MaxStack - Held);
		if (Added <= 0)
		{
			return 0;
		}
		Slot.ItemId = ItemId;
		Slot.Count = Held + Added;
		return Added;
	}

	/** 자동 넣기: 퀵슬롯의 같은 아이템 → 배낭의 같은 아이템 → 배낭 빈 칸 (UInventoryComp::AddItem과 같은 순서). 넣은 개수 */
	int32 AddToCarried(FInventorySnapshot& Carried, const UItemDefinitionDA& Item, const FPrimaryAssetId& ItemId, int32 Count)
	{
		const int32 Requested = AllowedCarried(Carried, Item, ItemId, Count);
		int32 Remaining = Requested;
		for (FItemStack& Slot : Carried.QuickSlots)
		{
			Remaining -= Slot.IsEmpty() ? 0 : PutInSlot(Slot, Item, ItemId, Remaining);
		}
		for (const bool bFillEmpty : {false, true})
		{
			for (FItemStack& Slot : Carried.Backpack)
			{
				if (Slot.IsEmpty() == bFillEmpty)
				{
					Remaining -= PutInSlot(Slot, Item, ItemId, Remaining);
				}
			}
		}
		return Requested - Remaining;
	}

	void AddMergedStack(TArray<FItemStack>& Items, const FPrimaryAssetId& ItemId, int32 Count)
	{
		if (FItemStack* Existing = Items.FindByPredicate([&ItemId](const FItemStack& Other) { return Other.ItemId == ItemId; }))
		{
			Existing->Count += Count;
		}
		else
		{
			Items.Add({ItemId, Count});
		}
	}
}

void UTownSubsys::GetCarriedCapacity(int32& OutBackpack, int32& OutSafePouch, int32& OutQuickSlots) const
{
	const UTownDS* Settings = GetDefault<UTownDS>();
	const FArmorGradeEffect* Effect = FindEquippedArmorEffect(Expedition);
	OutBackpack = FMath::Max(0, Settings->LoadoutBaseSlots + (Effect ? Effect->BackpackSlotBonus : 0));
	OutSafePouch = FMath::Max(0, Settings->CarriedSafePouchSlots + (Effect ? Effect->SafePouchSlotBonus : 0));
	OutQuickSlots = FMath::Max(0, Settings->CarriedQuickSlots);
}

int32 UTownSubsys::GetLoadoutCapacity() const
{
	int32 Backpack = 0;
	int32 SafePouch = 0;
	int32 QuickSlots = 0;
	GetCarriedCapacity(Backpack, SafePouch, QuickSlots);
	return Backpack;
}

const FInventorySnapshot& UTownSubsys::GetCarriedInventory() const
{
	static const FInventorySnapshot Empty;
	return Expedition ? Expedition->GetTownState().CarriedInventory : Empty;
}

const TArray<FItemStack>& UTownSubsys::GetPreparedLoadout() const
{
	return GetCarriedInventory().Backpack;
}

int32 UTownSubsys::GetCarriedItemCount(FPrimaryAssetId ItemId) const
{
	return CountCarried(GetCarriedInventory(), ItemId);
}

bool UTownSubsys::NormalizeCarriedInventory()
{
	if (!Expedition || Expedition->IsExpeditionActive())
	{
		return false;
	}

	FTownState& State = Expedition->GetMutableTownState();
	FInventorySnapshot& Carried = State.CarriedInventory;
	int32 Backpack = 0;
	int32 SafePouch = 0;
	int32 QuickSlots = 0;
	GetCarriedCapacity(Backpack, SafePouch, QuickSlots);

	bool bChanged = false;
	auto Fit = [&State, &bChanged](TArray<FItemStack>& Slots, int32 Size)
	{
		if (Slots.Num() == Size)
		{
			return;
		}
		bChanged = true;
		while (Slots.Num() > Size)
		{
			const FItemStack Slot = Slots.Pop();
			if (!Slot.IsEmpty())
			{
				AddStorageStack(State.TownItems, Slot.ItemId, Slot.Count);
			}
		}
		Slots.SetNum(Size);
	};
	Fit(Carried.Backpack, Backpack);
	Fit(Carried.SafePouch, SafePouch);
	Fit(Carried.QuickSlots, QuickSlots);

	// 옛 저장(M2-3 출정 준비 칸)을 배낭으로 옮긴다. 못 넣은 것은 보관함으로.
	if (!State.PreparedLoadout.IsEmpty())
	{
		bChanged = true;
		for (const FItemStack& Stack : State.PreparedLoadout)
		{
			if (Stack.IsEmpty())
			{
				continue;
			}
			const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(Stack.ItemId);
			const int32 Added = Item ? AddToCarried(Carried, *Item, Stack.ItemId, Stack.Count) : 0;
			if (Stack.Count > Added)
			{
				AddStorageStack(State.TownItems, Stack.ItemId, Stack.Count - Added);
			}
		}
		State.PreparedLoadout.Reset();
	}

	if (bChanged)
	{
		UE_LOG(LogTown, Log, TEXT("Town inventory resized to %d/%d/%d."), Backpack, SafePouch, QuickSlots);
	}
	return bChanged;
}

void UTownSubsys::EnsureCarriedInventory()
{
	if (NormalizeCarriedInventory())
	{
		Expedition->NotifyTownStateChanged();
	}
}

int32 UTownSubsys::MoveStorageToCarried(FPrimaryAssetId ItemId, int32 Count, EInventorySection Section, int32 SlotIndex)
{
	if (!CanUseTown() || Count <= 0)
	{
		return 0;
	}

	const bool bResized = NormalizeCarriedInventory();
	const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(ItemId);
	const int32 Available = GetTownItemCount(ItemId);
	int32 Moved = 0;
	FTownState& State = Expedition->GetMutableTownState();
	if (Item && Item->Category == EItemCategory::Consumable && Available > 0)
	{
		FInventorySnapshot& Carried = State.CarriedInventory;
		const int32 Requested = FMath::Min(Count, Available);
		if (SlotIndex == INDEX_NONE)
		{
			Moved = AddToCarried(Carried, *Item, ItemId, Requested);
		}
		else if (TArray<FItemStack>* Slots = GetCarriedSection(Carried, Section))
		{
			const bool bPlaceable = Section != EInventorySection::QuickSlot || Item->IsUsableConsumable();
			if (bPlaceable && Slots->IsValidIndex(SlotIndex))
			{
				Moved = PutInSlot((*Slots)[SlotIndex], *Item, ItemId, AllowedCarried(Carried, *Item, ItemId, Requested));
			}
		}
	}

	if (Moved > 0)
	{
		RemoveStorageItems(State.TownItems, ItemId, Moved);
		UE_LOG(LogTown, Log, TEXT("Moved %d x %s to town inventory."), Moved, *ItemId.ToString());
	}
	else
	{
		UE_LOG(LogTown, Log, TEXT("Cannot move %s to town inventory (category, slot or limit)."), *ItemId.ToString());
	}
	if (Moved > 0 || bResized)
	{
		Expedition->NotifyTownStateChanged();
	}
	return Moved;
}

bool UTownSubsys::MoveCarriedToStorage(EInventorySection Section, int32 SlotIndex)
{
	if (!CanUseTown())
	{
		return false;
	}

	FTownState& State = Expedition->GetMutableTownState();
	TArray<FItemStack>* Slots = GetCarriedSection(State.CarriedInventory, Section);
	if (!Slots || !Slots->IsValidIndex(SlotIndex) || (*Slots)[SlotIndex].IsEmpty())
	{
		return false;
	}

	const FItemStack Stack = (*Slots)[SlotIndex];
	if (Stack.Count > MAX_int32 - GetTownItemCount(Stack.ItemId))
	{
		return false;
	}
	(*Slots)[SlotIndex].Clear();
	AddStorageStack(State.TownItems, Stack.ItemId, Stack.Count);
	UE_LOG(LogTown, Log, TEXT("Returned %d x %s from town inventory to storage."), Stack.Count, *Stack.ItemId.ToString());
	Expedition->NotifyTownStateChanged();
	return true;
}

bool UTownSubsys::SetCarriedInventory(const FInventorySnapshot& Snapshot)
{
	if (!Expedition || Expedition->IsExpeditionActive())
	{
		return false;
	}

	FInventorySnapshot& Carried = Expedition->GetMutableTownState().CarriedInventory;
	if (Carried.Backpack.Num() != Snapshot.Backpack.Num() || Carried.SafePouch.Num() != Snapshot.SafePouch.Num()
		|| Carried.QuickSlots.Num() != Snapshot.QuickSlots.Num())
	{
		UE_LOG(LogTown, Warning, TEXT("Town inventory slot counts differ; ignored the pawn inventory change."));
		return false;
	}
	if (Carried.IsSameAs(Snapshot))
	{
		return true;
	}
	Carried = Snapshot;
	Expedition->NotifyTownStateChanged();
	return true;
}

int32 UTownSubsys::PrepareLoadoutItem(FPrimaryAssetId ItemId, int32 Count)
{
	return MoveStorageToCarried(ItemId, Count, EInventorySection::Backpack, INDEX_NONE);
}

int32 UTownSubsys::UnprepareLoadoutSlot(int32 SlotIndex, int32 Count)
{
	if (!CanUseTown() || Count <= 0)
	{
		return 0;
	}

	FTownState& State = Expedition->GetMutableTownState();
	if (!State.CarriedInventory.Backpack.IsValidIndex(SlotIndex) || State.CarriedInventory.Backpack[SlotIndex].IsEmpty())
	{
		return 0;
	}

	FItemStack& Slot = State.CarriedInventory.Backpack[SlotIndex];
	const FPrimaryAssetId ItemId = Slot.ItemId;
	const int32 Moved = FMath::Min(Count, Slot.Count);
	if (Moved > MAX_int32 - GetTownItemCount(ItemId))
	{
		return 0;
	}

	AddStorageStack(State.TownItems, ItemId, Moved);
	Slot.Count -= Moved;
	if (Slot.Count == 0)
	{
		Slot.Clear();
	}
	UE_LOG(LogTown, Log, TEXT("Returned %d x %s to storage."), Moved, *ItemId.ToString());
	Expedition->NotifyTownStateChanged();
	return Moved;
}

void UTownSubsys::KeepUsableItemsInCarried(const FInventorySnapshot& Source, TArray<FItemStack>& InOutRecovered, TArray<FItemStack>& OutKept)
{
	if (!Expedition)
	{
		return;
	}

	FInventorySnapshot& Carried = Expedition->GetMutableTownState().CarriedInventory;
	int32 Backpack = 0;
	int32 SafePouch = 0;
	int32 QuickSlots = 0;
	GetCarriedCapacity(Backpack, SafePouch, QuickSlots);
	Carried = {};
	Carried.Backpack.SetNum(Backpack);
	Carried.SafePouch.SetNum(SafePouch);
	Carried.QuickSlots.SetNum(QuickSlots);

	auto Keep = [&InOutRecovered, &OutKept](const FPrimaryAssetId& ItemId, int32 Count)
	{
		if (Count <= 0)
		{
			return;
		}
		AddMergedStack(OutKept, ItemId, Count);
		int32 Remaining = Count;
		for (FItemStack& Stack : InOutRecovered)
		{
			if (Remaining > 0 && !Stack.IsEmpty() && Stack.ItemId == ItemId)
			{
				const int32 Taken = FMath::Min(Remaining, Stack.Count);
				Stack.Count -= Taken;
				Remaining -= Taken;
			}
		}
		UE_LOG(LogTown, Log, TEXT("Kept %d x %s in town inventory on return."), Count, *ItemId.ToString());
	};

	// 1차: 같은 구역·같은 칸에. 2차: 그 자리에 못 넣은 것은 자동으로.
	TArray<FItemStack> Leftover;
	const TPair<const TArray<FItemStack>*, TArray<FItemStack>*> Sections[] = {
		{&Source.QuickSlots, &Carried.QuickSlots},
		{&Source.SafePouch, &Carried.SafePouch},
		{&Source.Backpack, &Carried.Backpack},
	};
	for (const TPair<const TArray<FItemStack>*, TArray<FItemStack>*>& Pair : Sections)
	{
		for (int32 Index = 0; Index < Pair.Key->Num(); ++Index)
		{
			const FItemStack& Stack = (*Pair.Key)[Index];
			const UItemDefinitionDA* Item = Stack.IsEmpty() ? nullptr : UItemDefinitionDA::Resolve(Stack.ItemId);
			if (!Item || !Item->IsUsableConsumable())
			{
				continue;
			}
			const int32 Put = Pair.Value->IsValidIndex(Index) ? PutInSlot((*Pair.Value)[Index], *Item, Stack.ItemId, Stack.Count) : 0;
			Keep(Stack.ItemId, Put);
			if (Stack.Count > Put)
			{
				Leftover.Add({Stack.ItemId, Stack.Count - Put});
			}
		}
	}
	for (const FItemStack& Stack : Leftover)
	{
		if (const UItemDefinitionDA* Item = UItemDefinitionDA::Resolve(Stack.ItemId))
		{
			Keep(Stack.ItemId, AddToCarried(Carried, *Item, Stack.ItemId, Stack.Count));
		}
	}
	InOutRecovered.RemoveAll([](const FItemStack& Stack) { return Stack.IsEmpty(); });
}

void UTownSubsys::HandleTownStateChanged()
{
	EnsureCarriedInventory();
}

// ============================================================================
// 룬 제작법 해금률 (M2-6) — 본문 T030. 계약은 헤더 주석.
// ============================================================================

float UTownSubsys::GetRuneUnlockProgress(FPrimaryAssetId RuneId) const
{
	if (IsRuneUnlocked(RuneId))
	{
		return 1.f;
	}
	return Expedition && RuneId.IsValid()
		? FMath::Clamp(Expedition->GetTownState().RuneUnlockProgress.FindRef(RuneId), 0.f, 1.f)
		: 0.f;
}

float UTownSubsys::GetRuneProgressPerReturn(FPrimaryAssetId RuneId) const
{
	if (!RuneId.IsValid() || RuneId.PrimaryAssetType != RuneAssetType)
	{
		return 0.f;
	}

	const UDataTable* Table = GetDefault<UTownDS>()->RuneUnlockTable.LoadSynchronous();
	const FRuneUnlockRow* Row = Table
		? Table->FindRow<FRuneUnlockRow>(RuneId.PrimaryAssetName, TEXT("Rune unlock progress"), false)
		: nullptr;
	if (Row)
	{
		return FMath::Clamp(Row->ProgressPerReturn, 0.f, 1.f);
	}

	static TSet<FPrimaryAssetId> WarnedRuneIds;
	if (!WarnedRuneIds.Contains(RuneId))
	{
		WarnedRuneIds.Add(RuneId);
		UE_LOG(LogTown, Warning, TEXT("Missing unlock progress data for rune %s in %s."),
			*RuneId.ToString(), *GetNameSafe(Table));
	}
	return 0.f;
}

TArray<FRuneUnlockChange> UTownSubsys::AddRuneUnlockProgress(const TArray<FPrimaryAssetId>& HeldRuneIds)
{
	TArray<FRuneUnlockChange> Changes;
	if (!Expedition)
	{
		return Changes;
	}

	TMap<FPrimaryAssetId, int32> Counts;
	TArray<FPrimaryAssetId> OrderedRuneIds;
	for (const FPrimaryAssetId& RuneId : HeldRuneIds)
	{
		if (!RuneId.IsValid() || RuneId.PrimaryAssetType != RuneAssetType || IsRuneUnlocked(RuneId))
		{
			continue;
		}

		int32& Count = Counts.FindOrAdd(RuneId);
		if (Count == 0)
		{
			OrderedRuneIds.Add(RuneId);
		}
		++Count;
	}

	FTownState& State = Expedition->GetMutableTownState();
	for (const FPrimaryAssetId& RuneId : OrderedRuneIds)
	{
		const float ProgressPerReturn = GetRuneProgressPerReturn(RuneId);
		if (ProgressPerReturn <= 0.f)
		{
			continue;
		}

		const float Before = GetRuneUnlockProgress(RuneId);
		const float After = FMath::Min(1.f, Before + ProgressPerReturn * Counts.FindChecked(RuneId));
		// 0.1 같은 증가량을 float로 여러 번 더하면 0.99999994에서 멈출 수 있어 허용 오차를 둔다.
		const bool bUnlocked = After >= 1.f - KINDA_SMALL_NUMBER && TryUnlockRune(State, RuneId);
		if (!bUnlocked)
		{
			State.RuneUnlockProgress.Add(RuneId, After);
		}
		Changes.Add({RuneId, Before, After, bUnlocked});
	}

	if (!Changes.IsEmpty())
	{
		Expedition->NotifyTownStateChanged();
	}
	return Changes;
}
