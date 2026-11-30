#include "Subsystem/ExpeditionSubsys.h"

#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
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
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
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
	TownState.StoredMaps.RemoveAt(MapIndex);
	if (!OpenLevel(Dungeon->DungeonLevel))
	{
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
	// TODO(T023)
	return false;
}

bool UExpeditionSubsys::EquipArmor(FGuid ArmorId)
{
	// TODO(T023)
	return false;
}

bool UExpeditionSubsys::SetWeaponRune(FGuid WeaponId, int32 SlotIndex, FPrimaryAssetId RuneId)
{
	// TODO(T023)
	return false;
}

bool UExpeditionSubsys::GetEquippedWeapon(FWeaponInstance& OutWeapon) const
{
	// TODO(T023)
	return false;
}

bool UExpeditionSubsys::GetEquippedArmor(FArmorInstance& OutArmor) const
{
	// TODO(T023)
	return false;
}
