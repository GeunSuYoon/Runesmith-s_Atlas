#include "Component/InventoryComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Data/ItemDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "Item/LootDropAct.h"
#include "RA.h"
#include "Subsystem/ExpeditionSubsys.h"

namespace
{
	int32 AllowedCount(const UInventoryComp& Inventory, const UItemDefinitionDA& Definition, int32 Requested)
	{
		if (Definition.MaxPerExpedition <= 0)
		{
			return Requested;
		}
		const int32 Held = Inventory.CountItem(Definition.GetPrimaryAssetId());
		return FMath::Clamp(Definition.MaxPerExpedition - Held, 0, Requested);
	}

	int32 FillBackpack(TArray<FItemStack>& Slots, FPrimaryAssetId ItemId, int32 Count, int32 MaxStack)
	{
		int32 Remaining = Count;
		for (bool bFillEmpty : {false, true})
		{
			for (FItemStack& Slot : Slots)
			{
				if (Remaining == 0)
				{
					return Count;
				}
				if (Slot.IsEmpty() != bFillEmpty || (!bFillEmpty && Slot.ItemId != ItemId))
				{
					continue;
				}
				const int32 Held = bFillEmpty ? 0 : Slot.Count;
				const int32 Added = FMath::Min(Remaining, MaxStack - Held);
				if (Added > 0)
				{
					Slot.ItemId = ItemId;
					Slot.Count = Held + Added;
					Remaining -= Added;
				}
			}
		}
		return Count - Remaining;
	}

	bool IsAvailableDrop(const ALootDropAct* Drop)
	{
		return IsValid(Drop) && !Drop->IsActorBeingDestroyed() && Drop->GetCount() > 0;
	}
}

UInventoryComp::UInventoryComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComp::BeginPlay()
{
	Super::BeginPlay();
	BackpackSlots.SetNum(GetBackpackSlotCount());
	SafePouchSlots.SetNum(GetSafePouchSlotCount());
	const UGameInstance* Game = GetWorld()->GetGameInstance();
	const UExpeditionSubsys* Expedition = Game ? Game->GetSubsystem<UExpeditionSubsys>() : nullptr;
	const TArray<FItemStack>& Items = Expedition && Expedition->IsExpeditionActive()
		? Expedition->GetActiveLaunch().Loadout : TestStartingItems;
	for (const FItemStack& Stack : Items)
	{
		AddItem(Stack.ItemId, Stack.Count);
	}
}

int32 UInventoryComp::AddItem(FPrimaryAssetId ItemId, int32 Count)
{
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	if (!Definition || Count <= 0)
	{
		UE_LOG(LogRA, Verbose, TEXT("[Inventory] Cannot add invalid item or quantity."));
		return 0;
	}
	const int32 Allowed = AllowedCount(*this, *Definition, Count);
	const int32 Added = FillBackpack(BackpackSlots, ItemId, Allowed, Definition->MaxStack);
	UE_LOG(LogRA, Log, TEXT("[Inventory] Added %d/%d %s (allowed %d)"), Added, Count, *ItemId.ToString(), Allowed);
	if (Added > 0)
	{
		BroadcastChanged();
	}
	return Added;
}

bool UInventoryComp::CanAddAny(FPrimaryAssetId ItemId) const
{
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	return Definition && Definition->MaxStack > 0 && AllowedCount(*this, *Definition, 1) > 0
		&& BackpackSlots.ContainsByPredicate([&](const FItemStack& Slot)
		{
			return Slot.IsEmpty() || (Slot.ItemId == ItemId && Slot.Count < Definition->MaxStack);
		});
}

bool UInventoryComp::TryPickup(ALootDropAct* Drop)
{
	if (!IsAvailableDrop(Drop))
	{
		return false;
	}
	const FPrimaryAssetId ItemId = Drop->GetItemId();
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	if (!Definition)
	{
		return false;
	}
	const int32 Count = Drop->GetCount();
	const int32 Allowed = AllowedCount(*this, *Definition, Count);
	if (Allowed == 0)
	{
		UE_LOG(LogRA, Log, TEXT("[Inventory] Expedition limit reached for %s"), *ItemId.ToString());
		return false;
	}
	const int32 Added = FillBackpack(BackpackSlots, ItemId, Allowed, Definition->MaxStack);
	if (Added == 0)
	{
		UE_LOG(LogRA, Log, TEXT("[Inventory] Backpack full for %s"), *ItemId.ToString());
		OnPickupBlocked.Broadcast(Drop);
		return false;
	}
	Drop->SetCount(Count - Added);
	UE_LOG(LogRA, Log, TEXT("[Inventory] Picked up %d/%d %s"), Added, Count, *ItemId.ToString());
	BroadcastChanged();
	return Added == Count;
}

bool UInventoryComp::ReplaceWithDrop(EInventorySection Section, int32 Index, ALootDropAct* Drop)
{
	TArray<FItemStack>& Slots = GetMutableSlots(Section);
	if (!Slots.IsValidIndex(Index) || !IsAvailableDrop(Drop))
	{
		return false;
	}
	const FItemStack Previous = Slots[Index];
	Slots[Index].Clear();
	if (!CanAddAny(Drop->GetItemId()))
	{
		Slots[Index] = Previous;
		return TryPickup(Drop);
	}
	UE_LOG(LogRA, Log, TEXT("[Inventory] Replacing slot %d, discarding %d %s"), Index, Previous.Count, *Previous.ItemId.ToString());
	return TryPickup(Drop);
}

bool UInventoryComp::DiscardSlot(EInventorySection Section, int32 Index)
{
	TArray<FItemStack>& Slots = GetMutableSlots(Section);
	if (!Slots.IsValidIndex(Index) || Slots[Index].IsEmpty())
	{
		return false;
	}
	UE_LOG(LogRA, Log, TEXT("[Inventory] Discarded %d %s"), Slots[Index].Count, *Slots[Index].ItemId.ToString());
	Slots[Index].Clear();
	BroadcastChanged();
	return true;
}

bool UInventoryComp::MoveSlot(EInventorySection FromSection, int32 FromIndex, EInventorySection ToSection, int32 ToIndex)
{
	TArray<FItemStack>& FromSlots = GetMutableSlots(FromSection);
	TArray<FItemStack>& ToSlots = GetMutableSlots(ToSection);
	if (!FromSlots.IsValidIndex(FromIndex) || !ToSlots.IsValidIndex(ToIndex))
	{
		return false;
	}
	FItemStack& From = FromSlots[FromIndex];
	FItemStack& To = ToSlots[ToIndex];
	if (&From == &To || From.IsEmpty())
	{
		return false;
	}
	if (!To.IsEmpty() && From.ItemId == To.ItemId)
	{
		const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(From.ItemId);
		if (!Definition || To.Count >= Definition->MaxStack)
		{
			return false;
		}
		const int32 Moved = FMath::Min(From.Count, Definition->MaxStack - To.Count);
		To.Count += Moved;
		From.Count -= Moved;
		if (From.Count == 0)
		{
			From.Clear();
		}
	}
	else
	{
		Swap(From, To);
	}
	BroadcastChanged();
	return true;
}

bool UInventoryComp::UseQuickSlot(int32 QuickSlot)
{
	if (QuickSlot <= 0)
	{
		return false;
	}
	for (EInventorySection Section : {EInventorySection::Backpack, EInventorySection::SafePouch})
	{
		const TArray<FItemStack>& Slots = GetSlots(Section);
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const UItemDefinitionDA* Definition = Slots[Index].IsEmpty() ? nullptr : UItemDefinitionDA::Resolve(Slots[Index].ItemId);
			if (Definition && Definition->QuickSlot == QuickSlot)
			{
				return UseSlot(Section, Index);
			}
		}
	}
	UE_LOG(LogRA, Verbose, TEXT("[Inventory] No item in quick slot %d"), QuickSlot);
	return false;
}

bool UInventoryComp::UseSlot(EInventorySection Section, int32 Index)
{
	TArray<FItemStack>& Slots = GetMutableSlots(Section);
	if (!Slots.IsValidIndex(Index) || Slots[Index].IsEmpty())
	{
		return false;
	}
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	if (!ASC || ASC->HasMatchingGameplayTag(RATags::State_Dead))
	{
		UE_LOG(LogRA, Log, TEXT("[Inventory] Cannot use item: owner dead or missing ASC."));
		return false;
	}
	const FItemStack Previous = Slots[Index];
	UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(Previous.ItemId);
	if (!Definition || !Definition->UseAbility)
	{
		UE_LOG(LogRA, Log, TEXT("[Inventory] No use ability for %s"), *Previous.ItemId.ToString());
		return false;
	}
	FGameplayAbilitySpecHandle Handle = GrantedUseAbilities.FindRef(Previous.ItemId);
	if (!ASC->FindAbilitySpecFromHandle(Handle))
	{
		Handle = ASC->GiveAbility(FGameplayAbilitySpec(Definition->UseAbility, 1, INDEX_NONE, Definition));
		if (!Handle.IsValid())
		{
			UE_LOG(LogRA, Warning, TEXT("[Inventory] Could not grant ability for %s"), *Previous.ItemId.ToString());
			return false;
		}
		GrantedUseAbilities.Add(Previous.ItemId, Handle);
	}
	if (--Slots[Index].Count == 0)
	{
		Slots[Index].Clear();
	}
	if (!ASC->TryActivateAbility(Handle))
	{
		Slots[Index] = Previous;
		UE_LOG(LogRA, Log, TEXT("[Inventory] Activation failed for %s"), *Previous.ItemId.ToString());
		return false;
	}
	UE_LOG(LogRA, Log, TEXT("[Inventory] Used %s"), *Previous.ItemId.ToString());
	BroadcastChanged();
	return true;
}

void UInventoryComp::SetSlotBonus(int32 BackpackBonus, int32 SafePouchBonus)
{
	BackpackSlotBonus = FMath::Clamp(BackpackBonus, 0, MAX_int32 - BaseBackpackSlots);
	SafePouchSlotBonus = FMath::Clamp(SafePouchBonus, 0, MAX_int32 - BaseSafePouchSlots);
	if (BackpackSlots.Num() == GetBackpackSlotCount() && SafePouchSlots.Num() == GetSafePouchSlotCount())
	{
		return;
	}
	BackpackSlots.SetNum(GetBackpackSlotCount());
	SafePouchSlots.SetNum(GetSafePouchSlotCount());
	BroadcastChanged();
}

FInventorySnapshot UInventoryComp::GetSnapshot() const
{
	FInventorySnapshot Snapshot;
	Snapshot.Backpack = BackpackSlots;
	Snapshot.SafePouch = SafePouchSlots;
	return Snapshot;
}

int32 UInventoryComp::CountItem(FPrimaryAssetId ItemId) const
{
	int64 Held = 0;
	for (EInventorySection Section : {EInventorySection::Backpack, EInventorySection::SafePouch})
	{
		for (const FItemStack& Slot : GetSlots(Section))
		{
			if (!Slot.IsEmpty() && Slot.ItemId == ItemId)
			{
				Held += Slot.Count;
			}
		}
	}
	return static_cast<int32>(FMath::Min<int64>(Held, MAX_int32));
}

const TArray<FItemStack>& UInventoryComp::GetSlots(EInventorySection Section) const
{
	return Section == EInventorySection::SafePouch ? SafePouchSlots : BackpackSlots;
}

FItemStack UInventoryComp::GetSlot(EInventorySection Section, int32 Index) const
{
	const TArray<FItemStack>& Slots = GetSlots(Section);
	return Slots.IsValidIndex(Index) ? Slots[Index] : FItemStack();
}

TArray<FItemStack>& UInventoryComp::GetMutableSlots(EInventorySection Section)
{
	return Section == EInventorySection::SafePouch ? SafePouchSlots : BackpackSlots;
}

void UInventoryComp::BroadcastChanged()
{
	OnInventoryChanged.Broadcast();
}
