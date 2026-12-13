#include "Subsystem/ExpeditionSubsys.h"
#include "Framework/RAProfiling.h"
#include "Subsystem/LoadingScreenSubsys.h"

#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/ExpeditionDS.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/TownDS.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "UObject/UObjectGlobals.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/QuestSubsys.h"
#include "Subsystem/TownSubsys.h"

DEFINE_LOG_CATEGORY(LogExpedition);

namespace
{
	int32 FindStoredMapIndex(const TArray<FStoredMap>& StoredMaps, FGuid MapId)
	{
		return StoredMaps.IndexOfByPredicate([MapId](const FStoredMap& Map)
		{
			return Map.MapId == MapId;
		});
	}

	void MergeItemStacks(TArray<FItemStack>& Items, const TArray<FItemStack>& Slots)
	{
		for (const FItemStack& Slot : Slots)
		{
			if (Slot.IsEmpty())
			{
				continue;
			}

			FItemStack* Existing = Items.FindByPredicate([&Slot](const FItemStack& Stack)
			{
				return Stack.ItemId == Slot.ItemId;
			});
			if (Existing)
			{
				const int64 Total = static_cast<int64>(Existing->Count) + Slot.Count;
				Existing->Count = static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
			}
			else
			{
				Items.Add(Slot);
			}
		}
	}
}

void UExpeditionSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UExpeditionSubsys::HandlePostLoadMap);

	if (!TownState.bInitialized)
	{
		TownState.Gold = GetDefault<UExpeditionDS>()->StartingGold;
		const UEquipmentDS* Equipment = GetDefault<UEquipmentDS>();
		TownState.OwnedWeapons = Equipment->StartingWeapons;
		TownState.OwnedArmors = Equipment->StartingArmors;
		TownState.OwnedRunes = Equipment->StartingRunes;
#if !UE_BUILD_SHIPPING
		if (Equipment->bGrantTestEquipment)
		{
			TownState.OwnedWeapons.Append(Equipment->TestWeapons);
			TownState.OwnedArmors.Append(Equipment->TestArmors);
			TownState.OwnedRunes.Append(Equipment->TestRunes);
		}
#endif

		for (FWeaponInstance& Weapon : TownState.OwnedWeapons)
		{
			if (!Weapon.Id.IsValid())
			{
				Weapon.Id = FGuid::NewGuid();
			}
		}
		for (FArmorInstance& Armor : TownState.OwnedArmors)
		{
			if (!Armor.Id.IsValid())
			{
				Armor.Id = FGuid::NewGuid();
			}
		}
		TownState.EquippedWeaponId = TownState.OwnedWeapons.IsEmpty() ? FGuid() : TownState.OwnedWeapons[0].Id;
		TownState.EquippedArmorId = TownState.OwnedArmors.IsEmpty() ? FGuid() : TownState.OwnedArmors[0].Id;

		// 거점 경제 (M2-3): 해금 룬, 개발용 시험 아이템
		const UTownDS* Town = GetDefault<UTownDS>();
		TownState.UnlockedRunes = Town->StartingUnlockedRunes;
		// 시험 아이템(bGrantTestItems)은 UTownSubsys::Initialize가 AddTownItems로 넣는다(제작서 해금 경로를 같이 시험하려고).
		TownState.bInitialized = true;
		GrantUnlockFreeMaps();
		OnTownStateChanged.Broadcast();
	}
}

int32 UExpeditionSubsys::GetNewMapPrice(const UDungeonDefinitionDA* Dungeon) const
{
	if (!Dungeon)
	{
		return 0;
	}
	if (Dungeon->NewMapFreeRule == ENewMapFreeRule::WhenNoMaps && TownState.StoredMaps.IsEmpty() && !PendingResult.bValid)
	{
		return 0;
	}
	return Dungeon->NewMapPrice;
}

void UExpeditionSubsys::GrantUnlockFreeMaps()
{
	for (const TSoftObjectPtr<UDungeonDefinitionDA>& DungeonPtr : GetDefault<UExpeditionDS>()->ExpeditionDungeons)
	{
		const UDungeonDefinitionDA* Dungeon = DungeonPtr.LoadSynchronous();
		if (!Dungeon || Dungeon->NewMapFreeRule != ENewMapFreeRule::GrantOnUnlock || TownState.FreeMapGrantedDungeons.Contains(DungeonPtr))
		{
			continue;
		}
		if (!CanStoreMap())
		{
			UE_LOG(LogExpedition, Log, TEXT("무료 지도 지급 보류(보관함 가득): %s"), *Dungeon->GetName());
			return;
		}

		FStoredMap Map;
		Map.MapId = FGuid::NewGuid();
		Map.Dungeon = DungeonPtr;
		Map.Record.MapSeed = Dungeon->MapSeed != 0 ? Dungeon->MapSeed : FMath::RandRange(1, MAX_int32 - 1);
		TownState.StoredMaps.Add(MoveTemp(Map));
		TownState.FreeMapGrantedDungeons.Add(DungeonPtr);
		UE_LOG(LogExpedition, Log, TEXT("무료 지도 지급: %s"), *Dungeon->GetName());
	}
}

FMapValuation UExpeditionSubsys::EvaluateMap(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record, int32 QuestReward)
{
	FMapValuation Value;
	Value.VisitedCells = Record.GetTotalVisitedCells();
	Value.SurveyedMarks = Record.GetTotalSurveyedMarks();
	Value.OpenedWalls = Record.GetTotalOpenedWalls();
	if (Dungeon)
	{
		Value.CellGold = Value.VisitedCells * Dungeon->GoldPerVisitedCell;
		Value.MarkGold = Value.SurveyedMarks * Dungeon->GoldPerSurveyedMark;
		Value.WallGold = Value.OpenedWalls * Dungeon->GoldPerOpenedWall;
	}
	Value.QuestReward = QuestReward;
	Value.Total = Value.CellGold + Value.MarkGold + Value.WallGold + Value.QuestReward;
	return Value;
}

FMapValuation UExpeditionSubsys::EvaluatePendingMap() const
{
	if (!PendingResult.bValid)
	{
		return {};
	}

	const UDungeonDefinitionDA* Dungeon = PendingResult.Dungeon.LoadSynchronous();
	return EvaluateMap(Dungeon, PendingResult.Record, GetQuestReward(Dungeon, PendingResult.Record));
}

FMapValuation UExpeditionSubsys::EvaluateStoredMap(FGuid MapId) const
{
	const int32 MapIndex = FindStoredMapIndex(TownState.StoredMaps, MapId);
	if (MapIndex == INDEX_NONE)
	{
		return {};
	}

	const FStoredMap& Map = TownState.StoredMaps[MapIndex];
	const UDungeonDefinitionDA* Dungeon = Map.Dungeon.LoadSynchronous();
	return EvaluateMap(Dungeon, Map.Record, GetQuestReward(Dungeon, Map.Record));
}

bool UExpeditionSubsys::StartNewExpedition(UDungeonDefinitionDA* Dungeon)
{
	if (!CanDepart() || !IsValid(Dungeon) || Dungeon->DungeonLevel.IsNull())
	{
		return false;
	}
	const int32 Price = GetNewMapPrice(Dungeon);
	if (TownState.Gold < Price)
	{
		UE_LOG(LogExpedition, Log, TEXT("새 지도 골드 부족: %s %dG (보유 %dG)"), *Dungeon->GetName(), Price, TownState.Gold);
		return false;
	}

	ActiveLaunch = {true, Dungeon, {}};
	TownState.Gold -= Price;
	GetEquippedWeapon(ActiveLaunch.Weapon);
	GetEquippedArmor(ActiveLaunch.Armor);
	ActiveLaunch.Inventory = MoveTemp(TownState.CarriedInventory);
	TownState.CarriedInventory = {};
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
		TownState.CarriedInventory = MoveTemp(ActiveLaunch.Inventory);
		TownState.Gold += Price;
		ActiveLaunch = {};
		return false;
	}

	UE_LOG(LogExpedition, Log, TEXT("새 지도로 출정: %s (-%dG)"), *Dungeon->GetName(), Price);
	OnTownStateChanged.Broadcast();
	return true;
}

bool UExpeditionSubsys::StartExpeditionWithStoredMap(FGuid MapId)
{
	if (!CanDepart())
	{
		return false;
	}

	const int32 MapIndex = FindStoredMapIndex(TownState.StoredMaps, MapId);
	if (MapIndex == INDEX_NONE)
	{
		return false;
	}

	const FStoredMap& Map = TownState.StoredMaps[MapIndex];
	const UDungeonDefinitionDA* Dungeon = Map.Dungeon.LoadSynchronous();
	if (!Dungeon || Dungeon->DungeonLevel.IsNull())
	{
		return false;
	}

	ActiveLaunch = {true, Map.Dungeon, Map};
	GetEquippedWeapon(ActiveLaunch.Weapon);
	GetEquippedArmor(ActiveLaunch.Armor);
	ActiveLaunch.Inventory = MoveTemp(TownState.CarriedInventory);
	TownState.CarriedInventory = {};
	TownState.StoredMaps.RemoveAt(MapIndex);
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
		TownState.CarriedInventory = MoveTemp(ActiveLaunch.Inventory);
		TownState.StoredMaps.Insert(MoveTemp(ActiveLaunch.CarriedMap), MapIndex);
		ActiveLaunch = {};
		return false;
	}

	UE_LOG(LogExpedition, Log, TEXT("보관 지도로 출정: %s, MapId=%s, MapSeed=%d"),
		*Dungeon->GetName(), *MapId.ToString(), ActiveLaunch.CarriedMap.Record.MapSeed);
	OnTownStateChanged.Broadcast();
	return true;
}

bool UExpeditionSubsys::FinishExpedition(APawn* ReturningPawn, bool bSurvived)
{
	UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = IsValid(ReturningPawn) ? ReturningPawn->GetWorld() : nullptr;
	if (!World && GameInstance)
	{
		World = GameInstance->GetWorld();
	}

	const FExpeditionLaunch Launch = ActiveLaunch;
	FInventorySnapshot Inventory;
	TArray<FPrimaryAssetId> TempRuneIds;
	if (IsValid(ReturningPawn))
	{
		if (const UInventoryComp* InventoryComp = ReturningPawn->FindComponentByClass<UInventoryComp>())
		{
			Inventory = InventoryComp->GetSnapshot();
		}
		if (URuneCombatComp* RuneCombat = ReturningPawn->FindComponentByClass<URuneCombatComp>())
		{
			for (const URuneDefinitionDA* Rune : RuneCombat->GetRunTempRunes())
			{
				if (IsValid(Rune))
				{
					TempRuneIds.Add(Rune->GetPrimaryAssetId());
				}
			}
			RuneCombat->ClearRunTempRunes();
		}
	}

	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	const bool bHasDungeon = Dungeon && Dungeon->HasDungeon();
	const bool bMapLost = !bSurvived && (!Launch.Dungeon.IsNull() || Launch.CarriedMap.IsValid()
		|| (!Launch.bActive && bHasDungeon));
	const bool bHadPendingMap = PendingResult.bValid;
	PendingResult = {};
	if (bSurvived && bHasDungeon)
	{
		if (bHadPendingMap)
		{
			UE_LOG(LogExpedition, Warning, TEXT("정산 대기 중인 지도를 이번 출정 지도로 덮어씁니다."));
		}
		PendingResult = {true, Dungeon->GetDefinition(), Dungeon->GetMapRecord(), Launch.CarriedMap.MapId};
	}

	ActiveLaunch = {};
	LastReport = {};
	if (bSurvived)
	{
		PendingResult.Inventory = Inventory;
		SettleReturn(Inventory, TempRuneIds);

		// 의뢰 완료 (M3-1): 조건을 채운 의뢰의 보상(완료금은 거점 골드로 바로)을 준다.
		UQuestSubsys* Quest = GameInstance ? GameInstance->GetSubsystem<UQuestSubsys>() : nullptr;
		if (Quest && PendingResult.bValid)
		{
			Quest->CompleteQuestsOnReturn(World, LastReport);
		}
	}
	else
	{
		LastReport.Dungeon = Launch.Dungeon;
		if (LastReport.Dungeon.IsNull() && bHasDungeon)
		{
			LastReport.Dungeon = Dungeon->GetDefinition();
		}
		SettleRescue(Inventory, Launch.Weapon, Launch.Armor, bMapLost);
	}

	UE_LOG(LogExpedition, Log, TEXT("정산: 생존=%d, 회수=%d줄, 소실=%d줄, 룬 해금률 변화=%d, 잃은 무기=%s, 잃은 방어구=%s, 구출 무기 지급=%d"),
		bSurvived, LastReport.RecoveredItems.Num(), LastReport.LostItems.Num(), LastReport.RuneUnlocks.Num(),
		*LastReport.LostWeapon.Weapon.ToString(), *LastReport.LostArmor.Armor.ToString(), LastReport.bRescueWeaponGranted);
	OnTownStateChanged.Broadcast();
	return OpenLevel(GetDefault<UExpeditionDS>()->TownLevel);
}

int32 UExpeditionSubsys::SellPendingMap()
{
	if (!PendingResult.bValid)
	{
		return 0;
	}

	const int32 Gold = EvaluatePendingMap().Total;
	TownState.Gold += Gold;
	PendingResult = {};
	UE_LOG(LogExpedition, Log, TEXT("이번 탐사 지도 판매: +%dG"), Gold);
	OnTownStateChanged.Broadcast();
	return Gold;
}

bool UExpeditionSubsys::StorePendingMap()
{
	if (!PendingResult.bValid || !CanStoreMap())
	{
		return false;
	}

	const FGuid MapId = PendingResult.SourceMapId.IsValid() ? PendingResult.SourceMapId : FGuid::NewGuid();
	TownState.StoredMaps.Add({MapId, PendingResult.Dungeon, MoveTemp(PendingResult.Record)});
	PendingResult = {};
	UE_LOG(LogExpedition, Log, TEXT("이번 탐사 지도 보관: MapId=%s"), *MapId.ToString());
	OnTownStateChanged.Broadcast();
	return true;
}

int32 UExpeditionSubsys::SellStoredMap(FGuid MapId)
{
	const int32 MapIndex = FindStoredMapIndex(TownState.StoredMaps, MapId);
	if (MapIndex == INDEX_NONE)
	{
		return 0;
	}

	const FStoredMap& Map = TownState.StoredMaps[MapIndex];
	const int32 Gold = EvaluateStoredMap(MapId).Total;
	TownState.Gold += Gold;
	TownState.StoredMaps.RemoveAt(MapIndex);
	UE_LOG(LogExpedition, Log, TEXT("보관 지도 판매: MapId=%s, +%dG"), *MapId.ToString(), Gold);
	GrantUnlockFreeMaps();
	OnTownStateChanged.Broadcast();
	return Gold;
}

bool UExpeditionSubsys::FindStoredMap(FGuid MapId, FStoredMap& OutMap) const
{
	const int32 MapIndex = FindStoredMapIndex(TownState.StoredMaps, MapId);
	if (MapIndex == INDEX_NONE)
	{
		return false;
	}

	OutMap = TownState.StoredMaps[MapIndex];
	return true;
}

bool UExpeditionSubsys::CanStoreMap() const
{
	return TownState.StoredMaps.Num() < GetDefault<UExpeditionDS>()->MaxStoredMaps;
}

bool UExpeditionSubsys::CanDepart() const
{
	return !PendingResult.bValid && !ActiveLaunch.bActive;
}

void UExpeditionSubsys::SetTownState(const FTownState& NewState)
{
	TownState = NewState;
	OnTownStateChanged.Broadcast();
}

int32 UExpeditionSubsys::GetQuestReward(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record) const
{
	// 의뢰 완료금은 귀환 즉시 거점 골드로 지급한다(2026-12-02 사용자 결정, UQuestSubsys::CompleteQuestsOnReturn).
	return 0;
}

void UExpeditionSubsys::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	PreloadedTownWorld = nullptr;
	Super::Deinitialize();
}

void UExpeditionSubsys::PreloadTownLevel()
{
	if (GIsEditor || bTownPreloadRequested || PreloadedTownWorld || !IsExpeditionActive())
	{
		return;
	}
	const TSoftObjectPtr<UWorld>& TownLevel = GetDefault<UExpeditionDS>()->TownLevel;
	if (TownLevel.IsNull())
	{
		return;
	}
	const FString PackageName = TownLevel.GetLongPackageName();
	if (FindPackage(nullptr, *PackageName))
	{
		return;
	}

	bTownPreloadRequested = true;
	TownPreloadStartTime = FPlatformTime::Seconds();
	RA_PROFILE_MARK(TEXT("RA TownPreloadBegin"));
	// 월드 종류는 Inactive로 둔다(기본값). Game으로 두면 던전을 떠날 때 엔진이 "정리되지 않은 옛 월드"로 본다.
	// 거점을 열 때 LoadMap이 Game으로 바꾼다.
	LoadPackageAsync(PackageName, FLoadPackageAsyncDelegate::CreateUObject(this, &UExpeditionSubsys::HandleTownPreloaded));
}

void UExpeditionSubsys::HandleTownPreloaded(const FName& PackageName, UPackage* Package, EAsyncLoadingResult::Type Result)
{
	if (!bTownPreloadRequested)
	{
		// 그사이 거점이 열렸다. 잡지 않는다.
		return;
	}
	bTownPreloadRequested = false;
	PreloadedTownWorld = Package && Result == EAsyncLoadingResult::Succeeded ? UWorld::FindWorldInPackage(Package) : nullptr;
	RA_PROFILE_MARK(TEXT("RA TownPreloadEnd"));
	UE_LOG(LogExpedition, Log, TEXT("거점 미리 불러오기 %s: %.0fms"), PreloadedTownWorld ? TEXT("끝") : TEXT("실패"), (FPlatformTime::Seconds() - TownPreloadStartTime) * 1000.0);
}

void UExpeditionSubsys::HandlePostLoadMap(UWorld* LoadedWorld)
{
	// 거점이 열렸으면 엔진이 그 월드를 쓰고 있으니 놓는다. 거점을 떠날 때까지 잡고 있으면 옛 월드 정리 검사에 걸린다.
	const FString TownPackage = GetDefault<UExpeditionDS>()->TownLevel.GetLongPackageName();
	if (LoadedWorld && LoadedWorld->GetOutermost()->GetName() == TownPackage)
	{
		PreloadedTownWorld = nullptr;
		bTownPreloadRequested = false;
	}
}

bool UExpeditionSubsys::OpenLevel(const TSoftObjectPtr<UWorld>& Level) const
{
	if (Level.IsNull())
	{
		UE_LOG(LogExpedition, Error, TEXT("이동할 레벨이 설정되지 않았습니다."));
		return false;
	}

	// 로딩 화면이 덮은 뒤 연다(2026-12-13). 위젯 클래스가 없으면 바로 연다.
	UGameInstance* GameInstance = GetGameInstance();
	TWeakObjectPtr<UGameInstance> WeakGameInstance = GameInstance;
	auto Open = [WeakGameInstance, Level]()
	{
		if (UGameInstance* GI = WeakGameInstance.Get())
		{
			RA_PROFILE_MARK(TEXT("RA OpenLevel %s"), *Level.GetAssetName());
			UGameplayStatics::OpenLevelBySoftObjectPtr(GI, Level);
		}
	};
	ULoadingScreenSubsys* Loading = GameInstance ? GameInstance->GetSubsystem<ULoadingScreenSubsys>() : nullptr;
	if (!Loading || !Loading->BeginLoading(Open))
	{
		Open();
	}
	return true;
}

// ============================================================================
// 장비·영구 룬 (M2-2) — 본문 T023
// ============================================================================

bool UExpeditionSubsys::EquipWeapon(FGuid WeaponId)
{
	if (!CanDepart() || !WeaponId.IsValid() || !TownState.OwnedWeapons.ContainsByPredicate([WeaponId](const FWeaponInstance& Weapon)
	{
		return Weapon.Id == WeaponId && Weapon.IsValid();
	}))
	{
		return false;
	}

	TownState.EquippedWeaponId = WeaponId;
	OnTownStateChanged.Broadcast();
	return true;
}

bool UExpeditionSubsys::EquipArmor(FGuid ArmorId)
{
	if (!CanDepart())
	{
		return false;
	}
	if (ArmorId.IsValid() && !TownState.OwnedArmors.ContainsByPredicate([ArmorId](const FArmorInstance& Armor)
	{
		return Armor.Id == ArmorId && Armor.IsValid();
	}))
	{
		return false;
	}

	TownState.EquippedArmorId = ArmorId;
	OnTownStateChanged.Broadcast();
	return true;
}

bool UExpeditionSubsys::SetWeaponRune(FGuid WeaponId, int32 SlotIndex, FPrimaryAssetId RuneId)
{
	if (!CanDepart() || !WeaponId.IsValid())
	{
		return false;
	}

	FWeaponInstance* Weapon = TownState.OwnedWeapons.FindByPredicate([WeaponId](const FWeaponInstance& Instance)
	{
		return Instance.Id == WeaponId && Instance.IsValid();
	});
	if (!Weapon)
	{
		return false;
	}

	FEquipmentGradeRow Grade;
	UEquipmentDS::FindGrade(Weapon->Grade, Grade);
	if (SlotIndex < 0 || SlotIndex >= Grade.PermanentSlots)
	{
		return false;
	}

	TArray<FPrimaryAssetId>& Slots = Weapon->PermanentRunes;
	const FPrimaryAssetId PreviousRune = Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex] : FPrimaryAssetId();
	if (RuneId != PreviousRune)
	{
		if (RuneId.IsValid())
		{
			const int32 OwnedIndex = TownState.OwnedRunes.Find(RuneId);
			if (OwnedIndex == INDEX_NONE)
			{
				return false;
			}
			TownState.OwnedRunes.RemoveAt(OwnedIndex);
		}
		if (PreviousRune.IsValid())
		{
			TownState.OwnedRunes.Add(PreviousRune);
		}
	}

	// 등급 데이터에서 칸이 줄었으면 넘친 룬은 보관함으로 돌려보낸다.
	for (int32 Index = Grade.PermanentSlots; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index].IsValid())
		{
			TownState.OwnedRunes.Add(Slots[Index]);
		}
	}
	Slots.SetNum(Grade.PermanentSlots);
	Slots[SlotIndex] = RuneId;

	OnTownStateChanged.Broadcast();
	return true;
}

bool UExpeditionSubsys::GetEquippedWeapon(FWeaponInstance& OutWeapon) const
{
	if (TownState.EquippedWeaponId.IsValid())
	{
		if (const FWeaponInstance* Weapon = TownState.OwnedWeapons.FindByPredicate([this](const FWeaponInstance& Instance)
		{
			return Instance.Id == TownState.EquippedWeaponId && Instance.IsValid();
		}))
		{
			OutWeapon = *Weapon;
			return true;
		}
	}

	OutWeapon = FWeaponInstance();
	return false;
}

bool UExpeditionSubsys::GetEquippedArmor(FArmorInstance& OutArmor) const
{
	if (TownState.EquippedArmorId.IsValid())
	{
		if (const FArmorInstance* Armor = TownState.OwnedArmors.FindByPredicate([this](const FArmorInstance& Instance)
		{
			return Instance.Id == TownState.EquippedArmorId && Instance.IsValid();
		}))
		{
			OutArmor = *Armor;
			return true;
		}
	}

	OutArmor = FArmorInstance();
	return false;
}

FTownState& UExpeditionSubsys::GetMutableTownState()
{
	return TownState;
}

void UExpeditionSubsys::NotifyTownStateChanged()
{
	OnTownStateChanged.Broadcast();
}

// ============================================================================
// 정산·저장 연결 (M2-6)
// ============================================================================

bool UExpeditionSubsys::RestoreSavedState(const FTownState& SavedTown, const FExpeditionResult& SavedPending)
{
	if (!SavedTown.bInitialized)
	{
		return false;
	}

	TownState = SavedTown;
	PendingResult = SavedPending;
	ActiveLaunch = {};
	LastReport = {};
	GrantUnlockFreeMaps();
	OnTownStateChanged.Broadcast();
	return true;
}

void UExpeditionSubsys::SettleReturn(const FInventorySnapshot& Inventory, const TArray<FPrimaryAssetId>& TempRuneIds)
{
	LastReport.bSurvived = true;
	LastReport.Dungeon = PendingResult.Dungeon;
	MergeItemStacks(LastReport.RecoveredItems, Inventory.Backpack);
	MergeItemStacks(LastReport.RecoveredItems, Inventory.SafePouch);
	MergeItemStacks(LastReport.RecoveredItems, Inventory.QuickSlots);

	if (UTownSubsys* Town = GetGameInstance()->GetSubsystem<UTownSubsys>())
	{
		Town->KeepUsableItemsInCarried(Inventory, LastReport.RecoveredItems, LastReport.KeptItems);
		LastReport.UnlockedRecipeCount = Town->AddTownItems(LastReport.RecoveredItems);
		LastReport.RuneUnlocks = Town->AddRuneUnlockProgress(TempRuneIds);
	}
	LastReport.bValid = true;
}

void UExpeditionSubsys::SettleRescue(const FInventorySnapshot& Inventory, const FWeaponInstance& Weapon, const FArmorInstance& Armor, bool bMapLost)
{
	LastReport.bSurvived = false;
	LastReport.bMapLost = bMapLost;
	MergeItemStacks(LastReport.RecoveredItems, Inventory.SafePouch);
	MergeItemStacks(LastReport.LostItems, Inventory.Backpack);
	MergeItemStacks(LastReport.LostItems, Inventory.QuickSlots);

	if (UTownSubsys* Town = GetGameInstance()->GetSubsystem<UTownSubsys>())
	{
		FInventorySnapshot PouchOnly;
		PouchOnly.SafePouch = Inventory.SafePouch;
		Town->KeepUsableItemsInCarried(PouchOnly, LastReport.RecoveredItems, LastReport.KeptItems);
		LastReport.UnlockedRecipeCount = Town->AddTownItems(LastReport.RecoveredItems);
	}

	const int32 WeaponIndex = TownState.OwnedWeapons.IndexOfByPredicate([&Weapon](const FWeaponInstance& Owned)
	{
		return Owned.Id == Weapon.Id;
	});
	if (Weapon.IsValid() && WeaponIndex != INDEX_NONE && RollEquipmentLoss(Weapon.Grade))
	{
		LastReport.LostWeapon = MoveTemp(TownState.OwnedWeapons[WeaponIndex]);
		TownState.OwnedWeapons.RemoveAt(WeaponIndex);
		if (TownState.EquippedWeaponId == Weapon.Id)
		{
			TownState.EquippedWeaponId = TownState.OwnedWeapons.IsEmpty() ? FGuid() : TownState.OwnedWeapons[0].Id;
		}
	}

	const int32 ArmorIndex = TownState.OwnedArmors.IndexOfByPredicate([&Armor](const FArmorInstance& Owned)
	{
		return Owned.Id == Armor.Id;
	});
	if (Armor.IsValid() && ArmorIndex != INDEX_NONE && RollEquipmentLoss(Armor.Grade))
	{
		LastReport.LostArmor = MoveTemp(TownState.OwnedArmors[ArmorIndex]);
		TownState.OwnedArmors.RemoveAt(ArmorIndex);
		if (TownState.EquippedArmorId == Armor.Id)
		{
			TownState.EquippedArmorId.Invalidate();
		}
	}

	LastReport.bRescueWeaponGranted = EnsureWeaponAfterLoss();
	LastReport.bValid = true;
}

bool UExpeditionSubsys::RollEquipmentLoss(EEquipmentGrade Grade) const
{
	FEquipmentGradeRow Row;
	return UEquipmentDS::FindGrade(Grade, Row) && Row.LossChance > 0.f && FMath::FRand() < Row.LossChance;
}

bool UExpeditionSubsys::EnsureWeaponAfterLoss()
{
	if (!TownState.OwnedWeapons.IsEmpty())
	{
		return false;
	}

	FWeaponInstance RescueWeapon = GetDefault<UEquipmentDS>()->RescueWeapon;
	if (!RescueWeapon.IsValid())
	{
		UE_LOG(LogExpedition, Warning, TEXT("구출 무기가 설정되지 않았습니다."));
		return false;
	}

	RescueWeapon.Id = FGuid::NewGuid();
	RescueWeapon.PermanentRunes.Reset();
	TownState.EquippedWeaponId = RescueWeapon.Id;
	TownState.OwnedWeapons.Add(MoveTemp(RescueWeapon));
	return true;
}
