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
#include "Subsystem/TownSubsys.h"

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

	/** 이미 그 아이템이 있는 칸에만 MaxStack까지 더 쌓는다(빈 칸은 쓰지 않는다). 넣은 개수 */
	int32 StackOnto(TArray<FItemStack>& Slots, FPrimaryAssetId ItemId, int32 Count, int32 MaxStack)
	{
		int32 Remaining = Count;
		for (FItemStack& Slot : Slots)
		{
			if (Remaining == 0)
			{
				break;
			}
			if (!Slot.IsEmpty() && Slot.ItemId == ItemId && Slot.Count < MaxStack)
			{
				const int32 Added = FMath::Min(Remaining, MaxStack - Slot.Count);
				Slot.Count += Added;
				Remaining -= Added;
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
	QuickSlots.SetNum(GetQuickSlotCount());
	const UGameInstance* Game = GetWorld()->GetGameInstance();
	const UExpeditionSubsys* Expedition = Game ? Game->GetSubsystem<UExpeditionSubsys>() : nullptr;
	if (Expedition && Expedition->IsExpeditionActive())
	{
		// 거점 인벤토리를 같은 칸에 그대로 (칸 수는 방어구 보너스까지 같은 공식이라 같다. 더 길면 늘린다)
		const FInventorySnapshot& Carried = Expedition->GetActiveLaunch().Inventory;
		auto CopyInto = [](TArray<FItemStack>& Slots, const TArray<FItemStack>& From)
		{
			if (From.Num() > Slots.Num())
			{
				Slots.SetNum(From.Num());
			}
			for (int32 Index = 0; Index < From.Num(); ++Index)
			{
				Slots[Index] = From[Index];
			}
		};
		CopyInto(BackpackSlots, Carried.Backpack);
		CopyInto(SafePouchSlots, Carried.SafePouch);
		CopyInto(QuickSlots, Carried.QuickSlots);
		BackpackSlotBonus = FMath::Max(BackpackSlotBonus, BackpackSlots.Num() - BaseBackpackSlots);
		SafePouchSlotBonus = FMath::Max(SafePouchSlotBonus, SafePouchSlots.Num() - BaseSafePouchSlots);
		BroadcastChanged();
		return;
	}
	if (bTownSynced)
	{
		PullFromTown();
	}
	for (const FItemStack& Stack : TestStartingItems)
	{
		AddItem(Stack.ItemId, Stack.Count);
	}
}

void UInventoryComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bTownSynced)
	{
		const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		if (UExpeditionSubsys* Expedition = Game ? Game->GetSubsystem<UExpeditionSubsys>() : nullptr)
		{
			Expedition->OnTownStateChanged.RemoveDynamic(this, &UInventoryComp::HandleTownStateChanged);
		}
		bTownSynced = false;
	}
	Super::EndPlay(EndPlayReason);
}

void UInventoryComp::BindTownInventory()
{
	const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UExpeditionSubsys* Expedition = Game ? Game->GetSubsystem<UExpeditionSubsys>() : nullptr;
	UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
	if (!Expedition || !Town || Expedition->IsExpeditionActive())
	{
		return;
	}
	if (!bTownSynced)
	{
		bTownSynced = true;
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UInventoryComp::HandleTownStateChanged);
		UE_LOG(LogRA, Log, TEXT("[Inventory] Synced with town inventory."));
	}
	Town->EnsureCarriedInventory();
	PullFromTown();
}

void UInventoryComp::HandleTownStateChanged()
{
	PullFromTown();
}

void UInventoryComp::PullFromTown()
{
	const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
	if (!bTownSynced || !Town || bApplyingTown)
	{
		return;
	}
	const FInventorySnapshot& Carried = Town->GetCarriedInventory();
	if (Carried.IsSameAs(GetSnapshot()))
	{
		return;
	}
	TGuardValue<bool> Guard(bApplyingTown, true);
	BackpackSlots = Carried.Backpack;
	SafePouchSlots = Carried.SafePouch;
	QuickSlots = Carried.QuickSlots;
	BackpackSlotBonus = FMath::Max(0, BackpackSlots.Num() - BaseBackpackSlots);
	SafePouchSlotBonus = FMath::Max(0, SafePouchSlots.Num() - BaseSafePouchSlots);
	OnInventoryChanged.Broadcast();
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
	const int32 Stacked = StackOnto(QuickSlots, ItemId, Allowed, Definition->MaxStack);
	const int32 Added = Stacked + FillBackpack(BackpackSlots, ItemId, Allowed - Stacked, Definition->MaxStack);
	UE_LOG(LogRA, Log, TEXT("[Inventory] Added %d/%d %s (allowed %d)"), Added, Count, *ItemId.ToString(), Allowed);
	if (Added > 0)
	{
		BroadcastChanged();
	}
	return Added;
}

int32 UInventoryComp::AddItemToQuickSlot(FPrimaryAssetId ItemId, int32 Count)
{
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	if (!Definition || Count <= 0 || !Definition->IsUsableConsumable())
	{
		return AddItem(ItemId, Count);
	}
	const int32 Allowed = AllowedCount(*this, *Definition, Count);
	const int32 InQuickSlots = FillBackpack(QuickSlots, ItemId, Allowed, Definition->MaxStack);
	const int32 Added = InQuickSlots + FillBackpack(BackpackSlots, ItemId, Allowed - InQuickSlots, Definition->MaxStack);
	UE_LOG(LogRA, Log, TEXT("[Inventory] Added %d/%d %s (quick slot %d)"), Added, Count, *ItemId.ToString(), InQuickSlots);
	if (Added > 0)
	{
		BroadcastChanged();
	}
	return Added;
}

bool UInventoryComp::CanAddAny(FPrimaryAssetId ItemId) const
{
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	if (!Definition || Definition->MaxStack <= 0 || AllowedCount(*this, *Definition, 1) == 0)
	{
		return false;
	}
	const auto HasRoom = [&](const FItemStack& Slot) { return !Slot.IsEmpty() && Slot.ItemId == ItemId && Slot.Count < Definition->MaxStack; };
	return QuickSlots.ContainsByPredicate(HasRoom)
		|| BackpackSlots.ContainsByPredicate([&](const FItemStack& Slot) { return Slot.IsEmpty() || HasRoom(Slot); });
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
	const int32 Stacked = StackOnto(QuickSlots, ItemId, Allowed, Definition->MaxStack);
	const int32 Added = Stacked + FillBackpack(BackpackSlots, ItemId, Allowed - Stacked, Definition->MaxStack);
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

	// 꺼낸 아이템은 버리지 않고 주운 드롭 자리에 같은 드롭 클래스로 떨어뜨린다(2026-11-30 사용자 결정).
	if (!Previous.IsEmpty())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ALootDropAct* Dropped = GetWorld()->SpawnActor<ALootDropAct>(Drop->GetClass(), Drop->GetActorLocation(), FRotator::ZeroRotator, Params))
		{
			Dropped->InitializeDrop(Previous.ItemId, Previous.Count);
		}
	}
	UE_LOG(LogRA, Log, TEXT("[Inventory] Replacing slot %d, dropped %d %s on the ground"), Index, Previous.Count, *Previous.ItemId.ToString());
	return TryPickup(Drop);
}

bool UInventoryComp::DiscardSlot(EInventorySection Section, int32 Index)
{
	if (bTownSynced)
	{
		// 거점에서는 파기하지 않고 창고로 (M3-4)
		const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr;
		return Town && Town->MoveCarriedToStorage(Section, Index);
	}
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
	// 퀵슬롯에는 쓸 수 있는 소모품만 들어간다(맞바꿀 때 반대쪽으로 가는 아이템도 같다).
	if (!CanPlaceInSection(From, ToSection) || !CanPlaceInSection(To, FromSection))
	{
		UE_LOG(LogRA, Log, TEXT("[Inventory] Only usable consumables can go into quick slots."));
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
	if (!QuickSlots.IsValidIndex(QuickSlot - 1) || QuickSlots[QuickSlot - 1].IsEmpty())
	{
		UE_LOG(LogRA, Verbose, TEXT("[Inventory] No item in quick slot %d"), QuickSlot);
		return false;
	}
	return UseSlot(EInventorySection::QuickSlot, QuickSlot - 1);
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
		Handle = ASC->GiveAbility(FGameplayAbilitySpec(Definition->UseAbility, FMath::Max(1, Definition->UseAbilityLevel), INDEX_NONE, Definition));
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
	Snapshot.QuickSlots = QuickSlots;
	return Snapshot;
}

int32 UInventoryComp::CountItem(FPrimaryAssetId ItemId) const
{
	int64 Held = 0;
	for (EInventorySection Section : {EInventorySection::Backpack, EInventorySection::SafePouch, EInventorySection::QuickSlot})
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
	switch (Section)
	{
	case EInventorySection::SafePouch: return SafePouchSlots;
	case EInventorySection::QuickSlot: return QuickSlots;
	default: return BackpackSlots;
	}
}

bool UInventoryComp::CanPlaceInSection(const FItemStack& Stack, EInventorySection Section)
{
	if (Stack.IsEmpty() || Section != EInventorySection::QuickSlot)
	{
		return true;
	}
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(Stack.ItemId);
	return Definition && Definition->IsUsableConsumable();
}

FItemStack UInventoryComp::GetSlot(EInventorySection Section, int32 Index) const
{
	const TArray<FItemStack>& Slots = GetSlots(Section);
	return Slots.IsValidIndex(Index) ? Slots[Index] : FItemStack();
}

TArray<FItemStack>& UInventoryComp::GetMutableSlots(EInventorySection Section)
{
	switch (Section)
	{
	case EInventorySection::SafePouch: return SafePouchSlots;
	case EInventorySection::QuickSlot: return QuickSlots;
	default: return BackpackSlots;
	}
}

void UInventoryComp::BroadcastChanged()
{
	OnInventoryChanged.Broadcast();
	if (bTownSynced && !bApplyingTown)
	{
		const UGameInstance* Game = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		if (UTownSubsys* Town = Game ? Game->GetSubsystem<UTownSubsys>() : nullptr)
		{
			Town->SetCarriedInventory(GetSnapshot());
		}
	}
}
