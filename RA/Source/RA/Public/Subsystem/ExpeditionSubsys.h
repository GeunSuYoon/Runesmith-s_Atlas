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

	/** 보관 지도의 판매가. 보관 지도에는 의뢰 완료금을 넣지 않는다(의뢰는 귀환 정산 때 한 번). 없으면 빈 값 */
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
	 * - ReturningPawn의 URuneCombatComp가 있으면 ClearRunTempRunes (README 6.3 "임시 룬은 귀환 후 사라진다")
	 * - bSurvived: UDungeonSubsys의 정의·GetMapRecord로 PendingResult를 만든다(SourceMapId = 들고 간 지도 ID).
	 * - !bSurvived: 지도는 남기지 않는다(들고 간 지도도 잃는다). 사망 정산 나머지는 M2-6.
	 * - ActiveLaunch를 비우고 UExpeditionDS::TownLevel을 연다. TownLevel이 없으면 상태만 바꾸고 false.
	 */
	UFUNCTION(BlueprintCallable, Category = "Expedition")
	bool FinishExpedition(APawn* ReturningPawn, bool bSurvived);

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

	// ---- 거점 경제 연결 (M2-3) ----
	// 보관함 아이템·해금·상점 지출·출정 준비물은 UTownSubsys가 이 상태를 직접 고친다(거점 자산을 한 구조체에 모아 저장이 그대로 쓰게).
	// 고친 쪽이 NotifyTownStateChanged를 부른다. 다른 곳에서는 쓰지 않는다.
	// 출정(StartNewExpedition·StartExpeditionWithStoredMap)은 TownState.PreparedLoadout을 ActiveLaunch.Loadout으로 옮기고 비운다
	// (레벨을 열지 못하면 되돌린다).

	FTownState& GetMutableTownState();

	void NotifyTownStateChanged();

	UPROPERTY(BlueprintAssignable, Category = "Expedition")
	FTownStateChangedSignature OnTownStateChanged;

protected:
	/**
	 * 의뢰 완료금 자리 (M3-1). 이번 출정 기록으로 완료한 의뢰의 보수를 돌려준다. 지금은 항상 0.
	 * M3-1에서 의뢰 데이터를 붙일 때 이 함수만 채운다.
	 */
	int32 GetQuestReward(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record) const;

private:
	/** 레벨을 연다. 경로가 비었으면 false */
	bool OpenLevel(const TSoftObjectPtr<UWorld>& Level) const;

	UPROPERTY()
	FTownState TownState;

	UPROPERTY()
	FExpeditionLaunch ActiveLaunch;

	UPROPERTY()
	FExpeditionResult PendingResult;
};
