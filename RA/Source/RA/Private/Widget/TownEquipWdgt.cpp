#include "Widget/TownEquipWdgt.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/EquipmentDS.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/RuneSocketSlotWdgt.h"
#include "Widget/TownEquipEntryWdgt.h"

namespace
{
	UExpeditionSubsys* GetTownExpedition(const UUserWidget& Widget)
	{
		UGameInstance* GameInstance = Widget.IsDesignTime() ? nullptr : Widget.GetGameInstance();
		return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	}

	bool CanChangeEquipment(const UExpeditionSubsys* Expedition)
	{
		return Expedition && !Expedition->IsExpeditionActive() && !Expedition->HasPendingResult();
	}

	const FWeaponInstance* FindTownWeapon(const FTownState& Town, const FGuid& WeaponId)
	{
		return WeaponId.IsValid() ? Town.OwnedWeapons.FindByPredicate([&WeaponId](const FWeaponInstance& Weapon)
		{
			return Weapon.Id == WeaponId && Weapon.IsValid();
		}) : nullptr;
	}

	int32 GetPermanentSlotCount(const FWeaponInstance& Weapon)
	{
		FEquipmentGradeRow Grade;
		UEquipmentDS::FindGrade(Weapon.Grade, Grade);
		return FMath::Max(Grade.PermanentSlots, 0);
	}

	URuneDefinitionDA* LoadTownRune(const FPrimaryAssetId& RuneId)
	{
		return RuneId.IsValid()
			? Cast<URuneDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(RuneId).TryLoad())
			: nullptr;
	}

	template <typename WidgetType, typename BindWidgetType>
	void SyncTownWidgets(UUserWidget* Owner, UPanelWidget* Panel, TSubclassOf<WidgetType> WidgetClass,
		int32 Count, TArray<TObjectPtr<WidgetType>>& Widgets, BindWidgetType BindWidget)
	{
		if (!Panel)
		{
			return;
		}

		while (Widgets.Num() > Count)
		{
			Widgets.Last()->RemoveFromParent();
			Widgets.Pop();
		}
		while (WidgetClass && Widgets.Num() < Count)
		{
			WidgetType* Widget = CreateWidget<WidgetType>(Owner, WidgetClass);
			if (!Widget || !Panel->AddChild(Widget))
			{
				break;
			}
			BindWidget(Widget);
			Widgets.Add(Widget);
		}
	}
}

void UTownEquipWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (UExpeditionSubsys* Expedition = GetTownExpedition(*this))
	{
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownEquipWdgt::HandleTownStateChanged);
	}
	Refresh();
}

void UTownEquipWdgt::NativeDestruct()
{
	if (UExpeditionSubsys* Expedition = GetTownExpedition(*this))
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownEquipWdgt::HandleTownStateChanged);
	}
	Super::NativeDestruct();
}

void UTownEquipWdgt::Refresh()
{
	const UExpeditionSubsys* Expedition = GetTownExpedition(*this);
	const FTownState EmptyTown;
	const FTownState& Town = Expedition ? Expedition->GetTownState() : EmptyTown;
	const bool bCanChangeEquipment = CanChangeEquipment(Expedition);

	const FWeaponInstance* SelectedWeapon = FindTownWeapon(Town, SelectedWeaponId);
	if (!SelectedWeapon)
	{
		SelectedWeapon = FindTownWeapon(Town, Town.EquippedWeaponId);
		SelectedWeaponId = SelectedWeapon ? SelectedWeapon->Id : FGuid();
		SelectedSocketIndex = INDEX_NONE;
	}

	SyncTownWidgets(this, WeaponList, EntryClass, Town.OwnedWeapons.Num(), WeaponEntries,
		[this](UTownEquipEntryWdgt* Entry)
		{
			Entry->OnEntrySelected.AddUniqueDynamic(this, &UTownEquipWdgt::HandleWeaponSelected);
		});
	for (int32 Index = 0; Index < WeaponEntries.Num(); ++Index)
	{
		const FWeaponInstance& Weapon = Town.OwnedWeapons[Index];
		UTownEquipEntryWdgt* Entry = WeaponEntries[Index];
		Entry->SetWeapon(Weapon, Weapon.Id == Town.EquippedWeaponId, SelectedWeapon && Weapon.Id == SelectedWeaponId);
		Entry->SetIsEnabled(bCanChangeEquipment);
	}

	SyncTownWidgets(this, ArmorList, EntryClass, Expedition ? Town.OwnedArmors.Num() + 1 : 0, ArmorEntries,
		[](UTownEquipEntryWdgt*) {});
	for (int32 Index = 0; Index < ArmorEntries.Num(); ++Index)
	{
		const FArmorInstance Armor = Index == 0 ? FArmorInstance() : Town.OwnedArmors[Index - 1];
		UTownEquipEntryWdgt* Entry = ArmorEntries[Index];
		Entry->SetArmor(Armor, Armor.Id == Town.EquippedArmorId);
		Entry->SetIsEnabled(bCanChangeEquipment);
	}

	if (SelectedWeaponValue)
	{
		const UWeaponDefinitionDA* Definition = SelectedWeapon
			? Cast<UWeaponDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(SelectedWeapon->Weapon).TryLoad())
			: nullptr;
		SelectedWeaponValue->SetText(Definition ? Definition->DisplayName : FText::GetEmpty());
	}

	const int32 PermanentSlotCount = SelectedWeapon ? GetPermanentSlotCount(*SelectedWeapon) : 0;
	if (SelectedSocketIndex >= PermanentSlotCount)
	{
		SelectedSocketIndex = INDEX_NONE;
	}

	SyncTownWidgets(this, SocketContainer, SocketSlotClass, PermanentSlotCount, SocketSlots,
		[this](URuneSocketSlotWdgt* SlotWidget)
		{
			SlotWidget->OnSocketClicked.AddUniqueDynamic(this, &UTownEquipWdgt::HandleSocketClicked);
		});
	for (int32 Index = 0; Index < SocketSlots.Num(); ++Index)
	{
		URuneSocketSlotWdgt* SlotWidget = SocketSlots[Index];
		const FPrimaryAssetId RuneId = SelectedWeapon->PermanentRunes.IsValidIndex(Index)
			? SelectedWeapon->PermanentRunes[Index] : FPrimaryAssetId();
		const ERuneSocketState State = RuneId.IsValid() ? ERuneSocketState::Permanent : ERuneSocketState::Empty;
		SlotWidget->SetSocket(Index, State, LoadTownRune(RuneId));
		SlotWidget->SetClickable(bCanChangeEquipment);
		SlotWidget->SetSelected(Index == SelectedSocketIndex);
	}

	SyncTownWidgets(this, OwnedRuneList, SocketSlotClass, Town.OwnedRunes.Num(), OwnedRuneSlots,
		[this](URuneSocketSlotWdgt* SlotWidget)
		{
			SlotWidget->OnSocketClicked.AddUniqueDynamic(this, &UTownEquipWdgt::HandleOwnedRuneClicked);
		});
	for (int32 Index = 0; Index < OwnedRuneSlots.Num(); ++Index)
	{
		URuneSocketSlotWdgt* SlotWidget = OwnedRuneSlots[Index];
		SlotWidget->SetSocket(Index, ERuneSocketState::Owned, LoadTownRune(Town.OwnedRunes[Index]));
		SlotWidget->SetClickable(bCanChangeEquipment);
		SlotWidget->SetSelected(false);
	}
	if (EmptyRunesNotice)
	{
		EmptyRunesNotice->SetVisibility(Town.OwnedRunes.IsEmpty()
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownEquipWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownEquipWdgt::HandleWeaponSelected(FGuid WeaponId)
{
	const UExpeditionSubsys* Expedition = GetTownExpedition(*this);
	if (CanChangeEquipment(Expedition) && FindTownWeapon(Expedition->GetTownState(), WeaponId))
	{
		SelectedWeaponId = WeaponId;
		SelectedSocketIndex = INDEX_NONE;
		Refresh();
	}
}

void UTownEquipWdgt::HandleSocketClicked(int32 SlotIndex)
{
	UExpeditionSubsys* Expedition = GetTownExpedition(*this);
	if (!CanChangeEquipment(Expedition))
	{
		return;
	}

	const FWeaponInstance* Weapon = FindTownWeapon(Expedition->GetTownState(), SelectedWeaponId);
	if (!Weapon || SlotIndex < 0 || SlotIndex >= GetPermanentSlotCount(*Weapon))
	{
		return;
	}

	if (Weapon->PermanentRunes.IsValidIndex(SlotIndex) && Weapon->PermanentRunes[SlotIndex].IsValid())
	{
		Expedition->SetWeaponRune(SelectedWeaponId, SlotIndex, FPrimaryAssetId());
	}
	else
	{
		SelectedSocketIndex = SlotIndex;
		Refresh();
	}
}

void UTownEquipWdgt::HandleOwnedRuneClicked(int32 RuneIndex)
{
	UExpeditionSubsys* Expedition = GetTownExpedition(*this);
	if (!CanChangeEquipment(Expedition))
	{
		return;
	}

	const FTownState& Town = Expedition->GetTownState();
	const FWeaponInstance* Weapon = FindTownWeapon(Town, SelectedWeaponId);
	if (!Weapon || !Town.OwnedRunes.IsValidIndex(RuneIndex))
	{
		return;
	}

	const FPrimaryAssetId RuneId = Town.OwnedRunes[RuneIndex];
	if (!RuneId.IsValid())
	{
		return;
	}

	const int32 SlotCount = GetPermanentSlotCount(*Weapon);
	const auto IsEmptySlot = [Weapon, SlotCount](int32 Index)
	{
		return Index >= 0 && Index < SlotCount &&
			(!Weapon->PermanentRunes.IsValidIndex(Index) || !Weapon->PermanentRunes[Index].IsValid());
	};
	if (IsEmptySlot(SelectedSocketIndex))
	{
		Expedition->SetWeaponRune(SelectedWeaponId, SelectedSocketIndex, RuneId);
		return;
	}

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		if (IsEmptySlot(Index))
		{
			Expedition->SetWeaponRune(SelectedWeaponId, Index, RuneId);
			return;
		}
	}
}
