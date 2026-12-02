#include "Subsystem/ExpeditionSubsys.h"

#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/ExpeditionDS.h"
#include "Data/TownDS.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/DungeonSubsys.h"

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
}

void UExpeditionSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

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
		OnTownStateChanged.Broadcast();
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
	return EvaluateMap(Map.Dungeon.LoadSynchronous(), Map.Record, 0);
}

bool UExpeditionSubsys::StartNewExpedition(UDungeonDefinitionDA* Dungeon)
{
	if (!CanDepart() || !IsValid(Dungeon) || Dungeon->DungeonLevel.IsNull())
	{
		return false;
	}

	ActiveLaunch = {true, Dungeon, {}};
	GetEquippedWeapon(ActiveLaunch.Weapon);
	GetEquippedArmor(ActiveLaunch.Armor);
	ActiveLaunch.Loadout = MoveTemp(TownState.PreparedLoadout);
	TownState.PreparedLoadout.Reset();
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
		TownState.PreparedLoadout = MoveTemp(ActiveLaunch.Loadout);
		ActiveLaunch = {};
		return false;
	}

	UE_LOG(LogExpedition, Log, TEXT("새 지도로 출정: %s"), *Dungeon->GetName());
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
	ActiveLaunch.Loadout = MoveTemp(TownState.PreparedLoadout);
	TownState.PreparedLoadout.Reset();
	TownState.StoredMaps.RemoveAt(MapIndex);
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
		TownState.PreparedLoadout = MoveTemp(ActiveLaunch.Loadout);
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

	if (IsValid(ReturningPawn))
	{
		if (URuneCombatComp* RuneCombat = ReturningPawn->FindComponentByClass<URuneCombatComp>())
		{
			UE_LOG(LogExpedition, Log, TEXT("귀환 시 비운 임시 룬: %d개"), RuneCombat->GetRunTempRunes().Num());
			RuneCombat->ClearRunTempRunes();
		}
	}

	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (bSurvived && Dungeon && Dungeon->HasDungeon())
	{
		if (PendingResult.bValid)
		{
			UE_LOG(LogExpedition, Warning, TEXT("정산 대기 중인 지도를 이번 출정 지도로 덮어씁니다."));
		}
		PendingResult = {true, Dungeon->GetDefinition(), Dungeon->GetMapRecord(), ActiveLaunch.CarriedMap.MapId};
	}
	if (bSurvived && IsValid(ReturningPawn))
	{
		if (const UInventoryComp* Inventory = ReturningPawn->FindComponentByClass<UInventoryComp>())
		{
			PendingResult.Inventory = Inventory->GetSnapshot();
		}
	}
	else if (!bSurvived)
	{
		// M2-6: SafePouch 보존
		PendingResult = {};
	}

	ActiveLaunch = {};
	UE_LOG(LogExpedition, Log, TEXT("귀환: 생존=%d, 지도 정산 대기=%d"), bSurvived, PendingResult.bValid);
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
	const int32 Gold = EvaluateMap(Map.Dungeon.LoadSynchronous(), Map.Record, 0).Total;
	TownState.Gold += Gold;
	TownState.StoredMaps.RemoveAt(MapIndex);
	UE_LOG(LogExpedition, Log, TEXT("보관 지도 판매: MapId=%s, +%dG"), *MapId.ToString(), Gold);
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
	// M3-1에서 의뢰 완료금을 계산한다.
	return 0;
}

bool UExpeditionSubsys::OpenLevel(const TSoftObjectPtr<UWorld>& Level) const
{
	if (Level.IsNull())
	{
		UE_LOG(LogExpedition, Error, TEXT("이동할 레벨이 설정되지 않았습니다."));
		return false;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(GetGameInstance(), Level);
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
// 정산·저장 연결 (M2-6) — 본문 T030. 계약은 헤더 주석.
// FinishExpedition의 정산 호출(위 함수 본문 수정)도 T030에서 한다.
// ============================================================================

bool UExpeditionSubsys::RestoreSavedState(const FTownState& SavedTown, const FExpeditionResult& SavedPending)
{
	return false;
}

void UExpeditionSubsys::SettleReturn(const FInventorySnapshot& Inventory, const TArray<FPrimaryAssetId>& TempRuneIds)
{
}

void UExpeditionSubsys::SettleRescue(const FInventorySnapshot& Inventory, const FWeaponInstance& Weapon, const FArmorInstance& Armor, bool bMapLost)
{
}

bool UExpeditionSubsys::RollEquipmentLoss(EEquipmentGrade Grade) const
{
	return false;
}

bool UExpeditionSubsys::EnsureWeaponAfterLoss()
{
	return false;
}
