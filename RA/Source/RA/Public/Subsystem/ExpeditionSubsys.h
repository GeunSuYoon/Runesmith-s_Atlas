#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/ExpeditionData.h"
#include "ExpeditionSubsys.generated.h"

class UDungeonDefinitionDA;
class APawn;

DECLARE_LOG_CATEGORY_EXTERN(LogExpedition, Log, All);

/** 골드·보관 지도·대기 중인 정산이 바뀌면 보낸다. 거점 화면이 받아 다시 그린다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTownStateChangedSignature);

/**
 * 출정 → 귀환 → 정산(판매/보관) → 재출정 흐름과 거점 자산(골드·보관 지도)을 가진다. (M1-4, README 2장·6.3·7.3)
 * 게임 인스턴스 서브시스템이라 레벨을 옮겨도 남는다. 저장(M2-6)은 FTownState를 URASG에 그대로 옮긴다.
 *
 * 흐름
 * 1. 거점: StartNewExpedition(던전) 또는 StartExpeditionWithStoredMap(지도 ID) → ActiveLaunch 기록 → 던전 정의의 DungeonLevel을 연다.
 *    보관 지도를 들고 가면 그 지도는 보관함에서 빠진다(들고 간 상태). 사망하면 잃는다(README 6.3 "이번 탐사 지도").
 * 2. 던전: ADungeonGridAct::BuildDungeon이 ActiveLaunch를 읽어 짓는다. 들고 간 지도가 있으면 UDungeonSubsys::BuildDungeonWithMap(MapSeed 고정, RunSeed 새로).
 * 3. 귀환: 1층 입구의 ADungeonReturnAct에서 E → FinishExpedition(폰, true) → 임시 룬 비우기 → PendingResult 기록 → TownLevel을 연다.
 * 4. 거점: PendingResult가 있으면 SellPendingMap 또는 StorePendingMap으로 정리해야 다시 출정할 수 있다(CanDepart).
 */
UCLASS()
class RA_API UExpeditionSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * 던전에 있는 동안 거점 레벨(UExpeditionDS::TownLevel)을 미리 비동기로 불러 둔다(2026-12-13 사용자 결정: 거점만, 던전 레벨은 그대로).
	 * 귀환할 때 엔진의 LoadMap이 이미 메모리에 있는 패키지를 찾아 디스크 로드를 건너뛴다.
	 * 출정 중이 아니거나, 에디터(PIE는 맵 이름이 달라 쓰지 못한다)이거나, 이미 불렀으면 아무것도 하지 않는다.
	 * 던전을 다 지은 뒤 ADungeonGridAct가 부른다. 다음 맵이 열리면 잡아 둔 월드를 놓는다.
	 */
	void PreloadTownLevel();

	// ---- 판매가 (README 7.3) ----

	/**
	 * 지도 판매가. VisitedCells·SurveyedMarks·OpenedWalls는 Record의 모든 층 합산
	 * (GetTotalVisitedCells·GetTotalSurveyedMarks·GetTotalOpenedWalls), 계수는 Dungeon의
	 * GoldPerVisitedCell·GoldPerSurveyedMark·GoldPerOpenedWall. Dungeon이 없으면 칸·표식·벽 골드는 0.
	 */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	static FMapValuation EvaluateMap(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record, int32 QuestReward);

	/** PendingResult의 판매가 (의뢰 완료금 포함). 없으면 빈 값 */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	FMapValuation EvaluatePendingMap() const;

	/** 보관 지도의 판매가. 없으면 빈 값 */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	FMapValuation EvaluateStoredMap(FGuid MapId) const;

	// ---- 출정 ----

	/** 새 지도로 출정. CanDepart가 false이거나 Dungeon·DungeonLevel이 없으면 false */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	bool StartNewExpedition(UDungeonDefinitionDA* Dungeon);

	/** 보관 지도를 들고 출정. 지도를 보관함에서 빼서 ActiveLaunch.CarriedMap에 둔다. 실패하면 보관함은 그대로 */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	bool StartExpeditionWithStoredMap(FGuid MapId);

	// ---- 귀환 ----

	/**
	 * 출정을 끝내고 거점으로 간다. 출정 없이 던전 레벨에서 바로 시작한 경우(테스트 레벨)도 현재 던전 기준으로 처리한다.
	 * 무사 귀환(귀환 지점·긴급 귀환 부적)과 구출 사망(APlayerChar 사망 후 UExpeditionDS::RescueDelay) 모두 여기로 온다.
	 *
	 * 순서 (M2-6, 본문 T030)
	 * 1. ReturningPawn에서 먼저 모은다: UInventoryComp::GetSnapshot(없으면 빈 값),
	 *    URuneCombatComp::GetRunTempRunes의 각 룬 GetPrimaryAssetId(같은 룬 여러 개면 여러 번, 없으면 빈 배열),
	 *    ActiveLaunch.Weapon·Armor·CarriedMap 사본. 그 뒤 ClearRunTempRunes (README 6.3 "임시 룬은 귀환 후 사라진다").
	 * 2. bSurvived: UDungeonSubsys의 정의·GetMapRecord로 PendingResult(+ Inventory 기록)를 만든다(SourceMapId = 들고 간 지도 ID).
	 *    !bSurvived: PendingResult를 비운다(이번 지도·들고 간 지도를 잃는다).
	 * 3. ActiveLaunch를 비운다(이후 저장이 거점 상태로 돌아간다).
	 * 4. 정산: bSurvived면 SettleReturn 후 UQuestSubsys::CompleteQuestsOnReturn(의뢰 완료, M3-1), 아니면 SettleRescue. 결과는 LastReport.
	 * 5. OnTownStateChanged → UExpeditionDS::TownLevel을 연다. TownLevel이 없으면 상태만 바꾸고 false.
	 */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	bool FinishExpedition(APawn* ReturningPawn, bool bSurvived);

	// ---- 정산 결과 (M2-6) ----

	/** 아직 보여 주지 않은 정산 결과가 있는가. 거점 PC가 BeginPlay에 보고 결과창을 연다 */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool HasLastReport() const { return LastReport.bValid; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	const FExpeditionReport& GetLastReport() const { return LastReport; }

	/** 결과창을 닫을 때 부른다. 다시 보여 주지 않는다 */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	void ClearLastReport() { LastReport = {}; }

	// ---- 정산 ----

	/** PendingResult를 판매해 골드에 더한다. 받은 골드를 돌려준다(없으면 0) */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	int32 SellPendingMap();

	/** PendingResult를 보관함에 넣는다. CanStoreMap이 false면 false. ID는 SourceMapId가 있으면 그대로, 없으면 새로 만든다. */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	bool StorePendingMap();

	/** 보관 지도를 판매한다. 받은 골드를 돌려준다(없으면 0) */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	int32 SellStoredMap(FGuid MapId);

	// ---- 조회 ----

	UFUNCTION(BlueprintPure, Category = "Expedition")
	int32 GetGold() const { return TownState.Gold; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	const TArray<FStoredMap>& GetStoredMaps() const { return TownState.StoredMaps; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool FindStoredMap(FGuid MapId, FStoredMap& OutMap) const;

	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool HasPendingResult() const { return PendingResult.bValid; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	const FExpeditionResult& GetPendingResult() const { return PendingResult; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool IsExpeditionActive() const { return ActiveLaunch.bActive; }

	UFUNCTION(BlueprintPure, Category = "Expedition")
	const FExpeditionLaunch& GetActiveLaunch() const { return ActiveLaunch; }

	/** 보관함에 자리가 있는가 (StoredMaps 수 < UExpeditionDS::MaxStoredMaps) */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool CanStoreMap() const;

	/** 출정할 수 있는가 (정산 대기 중인 지도가 없고 진행 중인 출정이 없다) */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	bool CanDepart() const;

	/**
	 * 이 던전의 새 지도 가격 (2026-12-03 사용자 결정): 던전 정의 NewMapPrice.
	 * 단 NewMapFreeRule = WhenNoMaps이고 보관함·정산 대기에 지도가 하나도 없으면 0. StartNewExpedition이 이만큼 골드를 빼고, 모자라면 거절한다.
	 */
	UFUNCTION(BlueprintPure, Category = "Expedition")
	int32 GetNewMapPrice(const UDungeonDefinitionDA* Dungeon) const;

	// ---- 장비·영구 룬 (M2-2, 본문 T023) ----
	//
	// 동작 계약
	// - 새 게임 초기화(Initialize에서 시작 골드를 넣는 곳)에서 UEquipmentDS의 StartingWeapons·StartingArmors·StartingRunes를
	//   TownState에 넣는다(무효 Id는 새 Guid). EquippedWeaponId = 첫 무기, EquippedArmorId = 첫 방어구(없으면 무효).
	// - EquipWeapon(Id): 보유 무기면 장착. EquipArmor(Id): 보유 방어구면 장착, 무효 Guid면 벗는다.
	// - SetWeaponRune(무기 Id, 칸, 룬 Id): 칸은 0 ~ 그 등급 PermanentSlots-1. PermanentRunes 길이를 PermanentSlots로 맞춘 뒤,
	//   그 칸에 룬이 있으면 OwnedRunes로 돌려보내고, 새 룬 Id가 유효하면 OwnedRunes에서 하나 꺼내 끼운다(없으면 실패).
	//   새 룬 Id가 무효면 빼기만 한다.
	// - 출정 중(IsExpeditionActive)이나 정산 대기(HasPendingResult) 중에는 위 셋 모두 false (장비는 거점에서만 바꾼다).
	// - StartNewExpedition·StartExpeditionWithStoredMap: ActiveLaunch.Weapon·Armor에 장착 장비 사본을 넣는다.
	// - 성공하면 OnTownStateChanged.

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool EquipWeapon(FGuid WeaponId);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool EquipArmor(FGuid ArmorId);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool SetWeaponRune(FGuid WeaponId, int32 SlotIndex, FPrimaryAssetId RuneId);

	/** 장착 무기. 없으면 false */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	bool GetEquippedWeapon(FWeaponInstance& OutWeapon) const;

	/** 장착 방어구. 없으면 false */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	bool GetEquippedArmor(FArmorInstance& OutArmor) const;

	// ---- 저장 연결 (M2-6) ----

	const FTownState& GetTownState() const { return TownState; }

	/** 불러온 거점 자산으로 바꾼다. OnTownStateChanged를 보낸다. */
	void SetTownState(const FTownState& NewState);

	/**
	 * 저장에서 불러온 상태로 바꾼다 (USaveSubsys가 게임 시작 때 한 번 부른다, M2-6 본문 T030).
	 * TownState = SavedTown, PendingResult = SavedPending, ActiveLaunch·LastReport는 비운다. OnTownStateChanged를 보낸다.
	 * SavedTown.bInitialized가 false면(망가진 저장) 아무것도 하지 않고 false.
	 */
	bool RestoreSavedState(const FTownState& SavedTown, const FExpeditionResult& SavedPending);

	// ---- 거점 경제 연결 (M2-3) ----
	// 보관함 아이템·해금·상점 지출·출정 준비물은 UTownSubsys가 이 상태를 직접 고친다(거점 자산을 한 구조체에 모아 저장이 그대로 쓰게).
	// 고친 쪽이 NotifyTownStateChanged를 부른다. 다른 곳에서는 쓰지 않는다.
	// 출정(StartNewExpedition·StartExpeditionWithStoredMap)은 TownState.CarriedInventory를 ActiveLaunch.Inventory로 옮기고 비운다
	// (레벨을 열지 못하면 되돌린다).

	FTownState& GetMutableTownState();

	void NotifyTownStateChanged();

	UPROPERTY(BlueprintAssignable, Category = "Expedition")
	FTownStateChangedSignature OnTownStateChanged;

protected:
	/** 지도 판매가의 의뢰 완료금. 의뢰 완료금은 귀환 즉시 지급하므로(2026-12-02 사용자 결정, UQuestSubsys::CompleteQuestsOnReturn) 늘 0 */
	int32 GetQuestReward(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record) const;

private:
	/**
	 * 출정 목록(UExpeditionDS::ExpeditionDungeons) 중 NewMapFreeRule = GrantOnUnlock이고 아직 받지 않은 던전마다
	 * 빈 지도(새 MapSeed, 기록 없음) 1장을 보관함에 넣고 FreeMapGrantedDungeons에 적는다. 보관함이 가득 차면 다음 기회로 미룬다.
	 * 새 게임 초기화·저장 복원·보관 지도 판매 때 부른다. 브로드캐스트는 부른 쪽이 한다
	 */
	void GrantUnlockFreeMaps();

	/** 레벨을 연다. 경로가 비었으면 false */
	bool OpenLevel(const TSoftObjectPtr<UWorld>& Level) const;

	// ---- 정산 (M2-6, 본문 T030) ----

	/**
	 * 무사 귀환 정산 (README 2장·6.3).
	 * - Inventory의 Backpack + SafePouch + QuickSlots 중 빈 칸이 아닌 것을 UTownSubsys::AddTownItems로 창고에 넣는다(제작서는 거기서 해금).
	 *   LastReport.RecoveredItems = 같은 ItemId를 합친 목록, UnlockedRecipeCount = AddTownItems 반환값.
	 * - TempRuneIds로 UTownSubsys::AddRuneUnlockProgress → LastReport.RuneUnlocks.
	 * - LastReport.bValid = true, bSurvived = true, Dungeon = PendingResult.Dungeon(없으면 비움).
	 * - 지도는 PendingResult로 남아 거점에서 판매/보관한다(기존 흐름).
	 */
	void SettleReturn(const FInventorySnapshot& Inventory, const TArray<FPrimaryAssetId>& TempRuneIds);

	/**
	 * 구출 사망 정산 (README 6.3 표).
	 * - SafePouch만 AddTownItems(100% 보존). Backpack + QuickSlots는 LastReport.LostItems(합친 목록)에 적고 버린다.
	 * - bMapLost = 새 지도 출정이었거나(Dungeon이 있음) CarriedMap.IsValid().
	 * - 무기: Weapon이 유효하고 OwnedWeapons에 같은 Id가 있으면 RollEquipmentLoss(Weapon.Grade). 잃으면 OwnedWeapons에서 지우고
	 *   (낀 영구 룬도 함께 사라진다, OwnedRunes로 돌려보내지 않는다) LastReport.LostWeapon = 그 인스턴스.
	 *   장착 무기를 잃었으면 남은 첫 무기를 장착한다.
	 * - 방어구: 같은 방식(개별 판정). 잃으면 OwnedArmors에서 지우고 장착 방어구였으면 EquippedArmorId = 무효(맨몸).
	 * - EnsureWeaponAfterLoss.
	 * - 임시 룬 해금률은 쌓지 않는다(무사 귀환만). LastReport.bValid = true, bSurvived = false.
	 * 출정 없이 테스트 레벨에서 죽으면 Weapon·Armor가 무효라 장비 판정은 건너뛴다.
	 */
	void SettleRescue(const FInventorySnapshot& Inventory, const FWeaponInstance& Weapon, const FArmorInstance& Armor, bool bMapLost);

	/** 등급 소실 판정: UEquipmentDS::FindGrade(Grade).LossChance > 0 && FMath::FRand() < LossChance. 난수는 시드와 무관(드롭과 같음) */
	bool RollEquipmentLoss(EEquipmentGrade Grade) const;

	/**
	 * 소프트락 방지 (README 6.3): OwnedWeapons가 비었으면 UEquipmentDS::RescueWeapon 사본(새 Guid)을 넣고 장착한 뒤 true.
	 * RescueWeapon이 무효면 경고 로그만 남기고 false. 무기가 남아 있으면 false.
	 */
	bool EnsureWeaponAfterLoss();

	/** 지난 정산 결과 (저장하지 않는다) */
	UPROPERTY()
	FExpeditionReport LastReport;

	UPROPERTY()
	FTownState TownState;

	UPROPERTY()
	FExpeditionLaunch ActiveLaunch;

	UPROPERTY()
	FExpeditionResult PendingResult;

	// ---- 거점 미리 불러오기 ----

	void HandlePostLoadMap(UWorld* LoadedWorld);
	void HandleTownPreloaded(const FName& PackageName, UPackage* Package, EAsyncLoadingResult::Type Result);

	/** 미리 불러온 거점 월드. GC가 지우지 않게 잡아 둔다. 다음 맵이 열리면 놓는다 */
	UPROPERTY(Transient)
	TObjectPtr<UWorld> PreloadedTownWorld;

	FDelegateHandle PostLoadMapHandle;
	bool bTownPreloadRequested = false;
	double TownPreloadStartTime = 0.0;
};
