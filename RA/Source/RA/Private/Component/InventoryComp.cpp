#include "Component/InventoryComp.h"

#include "Data/ItemDefinitionDA.h"
#include "Item/LootDropAct.h"

// 본문: T019

UInventoryComp::UInventoryComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComp::BeginPlay()
{
	Super::BeginPlay();
}

int32 UInventoryComp::AddItem(FPrimaryAssetId ItemId, int32 Count)
{
	return 0;
}

bool UInventoryComp::CanAddAny(FPrimaryAssetId ItemId) const
{
	return false;
}

bool UInventoryComp::TryPickup(ALootDropAct* Drop)
{
	return false;
}

bool UInventoryComp::ReplaceWithDrop(EInventorySection Section, int32 Index, ALootDropAct* Drop)
{
	return false;
}

bool UInventoryComp::DiscardSlot(EInventorySection Section, int32 Index)
{
	return false;
}

bool UInventoryComp::MoveSlot(EInventorySection FromSection, int32 FromIndex, EInventorySection ToSection, int32 ToIndex)
{
	return false;
}

bool UInventoryComp::UseQuickSlot(int32 QuickSlot)
{
	return false;
}

bool UInventoryComp::UseSlot(EInventorySection Section, int32 Index)
{
	return false;
}

void UInventoryComp::SetSlotBonus(int32 BackpackBonus, int32 SafePouchBonus)
{
}

FInventorySnapshot UInventoryComp::GetSnapshot() const
{
	return FInventorySnapshot();
}

int32 UInventoryComp::CountItem(FPrimaryAssetId ItemId) const
{
	return 0;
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
