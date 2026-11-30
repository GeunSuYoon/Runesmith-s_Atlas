#include "Widget/TownShopWdgt.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Data/ArmorDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/ShopDefinitionDA.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/Texture2D.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"
#include "Widget/TownItemGridWdgt.h"
#include "Widget/TownSellEntryWdgt.h"
#include "Widget/TownShopEntryWdgt.h"

// ---- 아래 본문은 T028 (Codex) ----

namespace
{
	template <typename EntryType>
	void TrimShopEntries(TArray<TObjectPtr<EntryType>>& Entries, int32 Count)
	{
		while (Entries.Num() > Count)
		{
			Entries.Last()->RemoveFromParent();
			Entries.Pop();
		}
	}

	template <typename EntryType>
	EntryType* AddShopEntry(UUserWidget* Owner, UPanelWidget* List, TSubclassOf<EntryType> EntryClass,
		TArray<TObjectPtr<EntryType>>& Entries)
	{
		if (!List || !EntryClass)
		{
			return nullptr;
		}

		EntryType* Entry = CreateWidget<EntryType>(Owner, EntryClass);
		if (!Entry || !List->AddChild(Entry))
		{
			return nullptr;
		}

		Entries.Add(Entry);
		return Entry;
	}
}

void UTownShopWdgt::RefreshFacility()
{
	const UExpeditionSubsys* Expedition = GetExpeditionSubsys();
	const UTownSubsys* Town = GetTownSubsys();
	const FTownState* State = Expedition ? &Expedition->GetTownState() : nullptr;
	const bool bShowShop = Shop && State && Town;
	const int32 Gold = bShowShop ? State->Gold : 0;
	const int32 Spent = bShowShop ? Town->GetShopSpent(Shop) : 0;
	const int32 NextUnlock = bShowShop ? Shop->GetNextUnlockSpent(Spent) : INDEX_NONE;
	const bool bCanUseTown = bShowShop && Town->CanUseTown();

	if (GoldValue)
	{
		GoldValue->SetText(bShowShop ? FText::AsNumber(Gold) : FText::GetEmpty());
	}
	if (SpentValue)
	{
		SpentValue->SetText(bShowShop ? FText::AsNumber(Spent) : FText::GetEmpty());
	}
	if (NextUnlockPanel)
	{
		NextUnlockPanel->SetVisibility(NextUnlock == INDEX_NONE ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (NextUnlockValue)
	{
		NextUnlockValue->SetText(NextUnlock == INDEX_NONE ? FText::GetEmpty() : FText::AsNumber(NextUnlock));
	}

	const int32 BuyCount = bShowShop ? Shop->Entries.Num() : 0;
	TrimShopEntries(BuyEntries, BuyCount);
	while (BuyEntries.Num() < BuyCount)
	{
		UTownShopEntryWdgt* Entry = AddShopEntry(this, BuyList.Get(), BuyEntryClass, BuyEntries);
		if (!Entry)
		{
			break;
		}
		Entry->OnBuyClicked.AddUniqueDynamic(this, &UTownShopWdgt::HandleBuyClicked);
	}
	for (int32 Index = 0; Index < BuyEntries.Num(); ++Index)
	{
		const FShopEntry& ShopEntry = Shop->Entries[Index];
		const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ShopEntry.ItemId);
		const bool bUnlocked = UShopDefinitionDA::IsEntryUnlocked(ShopEntry, Spent);
		const int32 Price = Definition ? Definition->BuyPrice : 0;
		const int32 OwnedCount = Definition ? Town->GetTownItemCount(ShopEntry.ItemId) : 0;
		const bool bCanBuy = bCanUseTown && bUnlocked && Price > 0 && Gold >= Price;
		BuyEntries[Index]->SetEntry(Index, Definition, Price, bUnlocked, ShopEntry.RequiredSpent, OwnedCount, bCanBuy);
	}

	const bool bShowEquipment = bShowShop && Shop->bBuysEquipment;
	if (EquipmentSellPanel)
	{
		EquipmentSellPanel->SetVisibility(bShowEquipment ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (ItemSellGrid)
	{
		ItemSellGrid->SetVisibility(bShowShop && Shop->bBuysItems ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	SellTargets.Reset();
	if (!bShowEquipment || !EquipmentSellList || !SellEntryClass)
	{
		TrimShopEntries(SellEntries, 0);
		return;
	}

	const auto AddSellRow = [this, bCanUseTown](const FSellTarget& Target, const FText& Name,
		UTexture2D* Icon, const FEquipmentGradeRow& Grade, int32 Price)
	{
		const int32 Index = SellTargets.Num();
		UTownSellEntryWdgt* Entry = nullptr;
		if (SellEntries.IsValidIndex(Index))
		{
			Entry = SellEntries[Index];
		}
		else
		{
			Entry = AddShopEntry(this, EquipmentSellList.Get(), SellEntryClass, SellEntries);
			if (!Entry)
			{
				return;
			}
			Entry->OnSellClicked.AddUniqueDynamic(this, &UTownShopWdgt::HandleSellClicked);
		}
		SellTargets.Add(Target);
		Entry->SetEntry(Index, Name, Icon, Grade.DisplayName, Grade.Color, Price, bCanUseTown && Price > 0);
	};

	UAssetManager& AssetManager = UAssetManager::Get();
	for (const FWeaponInstance& Weapon : State->OwnedWeapons)
	{
		if (!Weapon.IsValid() || !Weapon.Id.IsValid() || Weapon.Id == State->EquippedWeaponId)
		{
			continue;
		}
		const UWeaponDefinitionDA* Definition = Cast<UWeaponDefinitionDA>(AssetManager.GetPrimaryAssetPath(Weapon.Weapon).TryLoad());
		if (Definition)
		{
			FEquipmentGradeRow Grade;
			UEquipmentDS::FindGrade(Weapon.Grade, Grade);
			AddSellRow({FSellTarget::EKind::Weapon, Weapon.Id, {}}, Definition->DisplayName, Definition->Icon.Get(), Grade,
				Town->GetWeaponSellPrice(Weapon.Id));
		}
	}
	for (const FArmorInstance& Armor : State->OwnedArmors)
	{
		if (!Armor.IsValid() || !Armor.Id.IsValid() || Armor.Id == State->EquippedArmorId)
		{
			continue;
		}
		const UArmorDefinitionDA* Definition = UArmorDefinitionDA::Resolve(Armor.Armor);
		if (Definition)
		{
			FEquipmentGradeRow Grade;
			UEquipmentDS::FindGrade(Armor.Grade, Grade);
			AddSellRow({FSellTarget::EKind::Armor, Armor.Id, {}}, Definition->DisplayName, Definition->Icon.Get(), Grade,
				Town->GetArmorSellPrice(Armor.Id));
		}
	}
	for (const FPrimaryAssetId& RuneId : State->OwnedRunes)
	{
		const URuneDefinitionDA* Definition = RuneId.IsValid()
			? Cast<URuneDefinitionDA>(AssetManager.GetPrimaryAssetPath(RuneId).TryLoad()) : nullptr;
		if (Definition)
		{
			AddSellRow({FSellTarget::EKind::Rune, {}, RuneId}, Definition->DisplayName, Definition->Icon.LoadSynchronous(),
				FEquipmentGradeRow(), Town->GetRuneSellPrice(RuneId));
		}
	}
	TrimShopEntries(SellEntries, SellTargets.Num());
}

void UTownShopWdgt::OnFacilitySet()
{
	Shop = Cast<UShopDefinitionDA>(GetFacilityData());
	if (!Shop)
	{
		UE_LOG(LogTown, Warning, TEXT("Shop facility has no shop definition."));
	}
	if (BuyTabButton)
	{
		BuyTabButton->OnClicked.AddUniqueDynamic(this, &UTownShopWdgt::HandleBuyTab);
	}
	if (SellTabButton)
	{
		SellTabButton->OnClicked.AddUniqueDynamic(this, &UTownShopWdgt::HandleSellTab);
	}
	if (ItemSellGrid)
	{
		ItemSellGrid->SetShop(Shop);
	}
}

void UTownShopWdgt::HandleBuyClicked(int32 EntryIndex)
{
	UTownSubsys* Town = GetTownSubsys();
	if (Town && Shop && Shop->Entries.IsValidIndex(EntryIndex))
	{
		Town->BuyItem(Shop, Shop->Entries[EntryIndex].ItemId, 1);
	}
}

void UTownShopWdgt::HandleSellClicked(int32 EntryIndex)
{
	UTownSubsys* Town = GetTownSubsys();
	if (!Town || !Shop || !Shop->bBuysEquipment || !SellTargets.IsValidIndex(EntryIndex))
	{
		return;
	}

	// A successful sale can refresh the screen and replace SellTargets.
	const FSellTarget Target = SellTargets[EntryIndex];
	switch (Target.Kind)
	{
	case FSellTarget::EKind::Weapon:
		Town->SellWeapon(Shop, Target.Id);
		break;
	case FSellTarget::EKind::Armor:
		Town->SellArmor(Shop, Target.Id);
		break;
	case FSellTarget::EKind::Rune:
		Town->SellRune(Shop, Target.RuneId);
		break;
	}
}

void UTownShopWdgt::HandleBuyTab()
{
	if (PageSwitcher && PageSwitcher->GetNumWidgets() > 0)
	{
		PageSwitcher->SetActiveWidgetIndex(0);
	}
}

void UTownShopWdgt::HandleSellTab()
{
	if (PageSwitcher && PageSwitcher->GetNumWidgets() > 1)
	{
		PageSwitcher->SetActiveWidgetIndex(1);
	}
}
