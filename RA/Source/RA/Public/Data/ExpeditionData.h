#pragma once

#include "CoreMinimal.h"
#include "Data/DungeonLayout.h"
#include "Data/EquipmentData.h"
#include "Data/InventoryData.h"
#include "ExpeditionData.generated.h"

class UDungeonDefinitionDA;

/**
 * 지도 판매가 내역 (README 7.3).
 * Total = CellGold + MarkGold + WallGold + QuestReward
 * CellGold = VisitedCells × 던전 정의 GoldPerVisitedCell, MarkGold = SurveyedMarks × GoldPerSurveyedMark,
 * WallGold = OpenedWalls × GoldPerOpenedWall (모든 층 합산)
 */
USTRUCT(BlueprintType)
struct RA_API FMapValuation
{
	GENERATED_BODY()

	/** 모든 층에서 들른 서로 다른 칸 수 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 VisitedCells = 0;

	/** 모든 층에서 조사한 표식 수 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 SurveyedMarks = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 CellGold = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 MarkGold = 0;

	/** 모든 층에서 부순 서로 다른 금 간 벽 수 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 OpenedWalls = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 WallGold = 0;

	/** 의뢰 완료금. 2026-12-02 사용자 결정으로 의뢰 완료금은 귀환 즉시 골드로 지급하므로 지도 판매가에는 늘 0 (UExpeditionSubsys::GetQuestReward) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 QuestReward = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map Value")
	int32 Total = 0;
};

/**
 * 거점 보관함의 지도 한 장. 저장(URASG, M2-6)에 그대로 들어가므로 UPROPERTY만으로 상태를 표현한다.
 * 판매가는 저장하지 않고 볼 때마다 던전 정의의 현재 계수로 다시 계산한다(밸런스 변경 반영).
 */
USTRUCT(BlueprintType)
struct RA_API FStoredMap
{
	GENERATED_BODY()

	/** 보관함 안에서 지도를 가리키는 ID. 처음 보관할 때 만든다. 무효면 "지도 없음" */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FGuid MapId;

	/** 이 지도의 던전 (DataAsset 경로로 저장된다) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;

	/** 지도에 그려진 기록. Record.MapSeed가 재출정 때 고정되는 지형 시드다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FDungeonMapRecord Record;

	bool IsValid() const { return MapId.IsValid(); }
};

/** 거점 자산 (README 6.3 "거점 자산 & 해금 기록"). M2-6에서 URASG가 이 구조체를 그대로 저장·복원한다. */
USTRUCT(BlueprintType)
struct RA_API FTownState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	int32 Gold = 0;

	/** 보관한 지도 (보관한 순서) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FStoredMap> StoredMaps;

	/** 보유 무기 (M2-2). 장착은 EquippedWeaponId */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FWeaponInstance> OwnedWeapons;

	/** 보유 방어구 (M2-2). 장착은 EquippedArmorId(무효면 맨몸) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FArmorInstance> OwnedArmors;

	/** 무기에 끼지 않은 보유 영구 룬 (같은 룬 여러 개 가능). 대장간 제작(M2-3)이 늘린다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FPrimaryAssetId> OwnedRunes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	FGuid EquippedWeaponId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	FGuid EquippedArmorId;

	/**
	 * 거점 보관함의 아이템 (M2-3, 보관함 [재료·부산물] 탭). 같은 아이템은 한 줄에 자동으로 쌓이고 칸·스택 한도가 없다(README 6.1).
	 * 재료·부산물·소비템·남는 제작서가 들어간다. 부산물도 자동 판매하지 않고 여기 보관했다가 상점에서 판다(2026-11-30 사용자 결정).
	 * 늘리고 줄이는 곳은 UTownSubsys(AddTownItems·RemoveTownItem)뿐이다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FItemStack> TownItems;

	/** 해금된 제작식 ID ("Recipe:DA_Recipe_..."). bUnlockedByDefault 제작식은 넣지 않아도 보인다 (M2-3) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FPrimaryAssetId> UnlockedRecipes;

	/** 영구 해금된 룬 ID ("Rune:DA_Rune_..."). 대장간 룬 제작 조건 (README 5장). 해금률(RuneUnlockProgress)이 1에 닿으면 여기로 옮긴다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FPrimaryAssetId> UnlockedRunes;

	/**
	 * 룬별 누적 제작법 해금률 0~1 (M2-6, README 5장·6.3 "누적 룬 제작법 해금률"). 키 = 룬 ID.
	 * 무사 귀환 때 UTownSubsys::AddRuneUnlockProgress가 늘리고, 1에 닿으면 UnlockRune 후 키를 지운다(해금 여부는 UnlockedRunes로 판단).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TMap<FPrimaryAssetId, float> RuneUnlockProgress;

	/** 상점별 누적 지출 골드 (키 = 상점 ID "Shop:DA_Shop_..."). 진열 해금에 쓴다 (2026-11-30 사용자 결정) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TMap<FPrimaryAssetId, int32> ShopSpent;

	/**
	 * (옛 저장 호환) M2-3 출정 준비 칸. M3-4부터 CarriedInventory를 쓴다. 불러온 저장에 남아 있으면
	 * UTownSubsys가 CarriedInventory 배낭으로 옮기고(넘치면 보관함) 비운다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FItemStack> PreparedLoadout;

	/**
	 * 거점 인벤토리 = 다음 출정에 들고 가는 탐사 배낭 그대로 (M3-4 사용자 결정). 배낭·안전 주머니·퀵슬롯 칸 순서 유지.
	 * 거점의 폰 UInventoryComp가 이 값과 동기화된다(UInventoryComp::BindTownInventory). 칸 수는 UTownSubsys::GetCarriedCapacity.
	 * 출정하면 FExpeditionLaunch::Inventory로 넘어가 비워지고, 귀환 정산이 쓸 수 있는 소모품만 다시 넣는다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	FInventorySnapshot CarriedInventory;

	/** 완료한 의뢰 ID ("Quest:DA_Quest_...", M3-1). README 6.3 "완료 의뢰 유지"·8.1 저장 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FPrimaryAssetId> CompletedQuests;

	/**
	 * 훈련장 튜토리얼을 끝냈거나 건너뛰었는지 (M3-2, 사용자 결정 12-02). false면 거점에 들어올 때 훈련장에서 튜토리얼을 시작한다.
	 * UTutorialSubsys가 끝낼 때 true로 바꾸고 NotifyTownStateChanged(저장)
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	bool bTutorialCompleted = false;

	/** 빈 지도 1장을 이미 받은 던전 (ENewMapFreeRule::GrantOnUnlock, 2026-12-03 사용자 결정). UExpeditionSubsys가 채운다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<TSoftObjectPtr<UDungeonDefinitionDA>> FreeMapGrantedDungeons;

	/** 시작 골드를 넣었는지. 새 게임에서 한 번만 UExpeditionDS::StartingGold를 넣는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	bool bInitialized = false;
};

/** 진행 중인 출정. 거점에서 출발할 때 만들고, 던전 레벨의 ADungeonGridAct가 읽어 던전을 짓는다. */
USTRUCT(BlueprintType)
struct RA_API FExpeditionLaunch
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;

	/** 들고 간 보관 지도. CarriedMap.IsValid()가 false면 새 지도로 출정 (MapSeed는 던전 정의 값, 0이면 무작위) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FStoredMap CarriedMap;

	/** 들고 간 거점 인벤토리(FTownState::CarriedInventory). 던전에서 UInventoryComp::BeginPlay가 같은 칸에 그대로 넣는다 (M3-4) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FInventorySnapshot Inventory;

	/** 들고 간 무기 (출정 순간 장착 무기의 사본). 던전에서 UEquipmentComp가 적용한다(M2-2) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FWeaponInstance Weapon;

	/** 입고 간 방어구. 무효면 맨몸 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FArmorInstance Armor;
};

/** 무사 귀환 뒤 거점에서 판매/보관을 고르기 전까지 남아 있는 이번 출정의 지도 */
USTRUCT(BlueprintType)
struct RA_API FExpeditionResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;

	/** 이번 출정이 끝난 시점의 지도 기록 (보관 지도를 들고 갔다면 그 기록과 합친 것) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FDungeonMapRecord Record;

	/** 보관 지도를 들고 갔다면 그 지도의 ID. 다시 보관할 때 이 ID를 그대로 쓴다. 새 지도면 무효 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FGuid SourceMapId;

	/** 귀환한 순간의 배낭·안전 주머니 (기록용). 아이템은 M2-6부터 FinishExpedition이 곧바로 창고에 정산하므로 여기서 다시 넣지 않는다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FInventorySnapshot Inventory;
};

/** 귀환 정산에서 룬 하나의 해금률 변화 (M2-6) */
USTRUCT(BlueprintType)
struct RA_API FRuneUnlockChange
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition", meta = (AllowedTypes = "Rune"))
	FPrimaryAssetId RuneId;

	/** 정산 전 해금률 0~1 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	float Before = 0.f;

	/** 정산 후 해금률 0~1 (해금되면 1) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	float After = 0.f;

	/** 이번 정산으로 영구 해금됐다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bUnlocked = false;
};

/**
 * 지난 출정의 정산 결과 (M2-6). 거점에 도착하면 결과창(UExpeditionReportWdgt)이 한 번 보여 주고 지운다(ClearLastReport).
 * 저장하지 않는다(보여 주기 전용). 무사 귀환과 구출 사망을 같은 구조체로 담는다.
 */
USTRUCT(BlueprintType)
struct RA_API FExpeditionReport
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bValid = false;

	/** true = 무사 귀환, false = 구출 사망 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bSurvived = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;

	/**
	 * 창고(TownItems)에 넣은 아이템. 귀환 = 배낭 + 안전 주머니 + 퀵슬롯, 사망 = 안전 주머니. 같은 ItemId는 한 줄로 합친다.
	 * 쓸 수 있는 소모품은 인벤토리에 남기므로(KeptItems) 여기 들어가지 않는다(인벤토리 칸이 모자라 넘친 것만).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FItemStack> RecoveredItems;

	/** 거점 인벤토리(FTownState::CarriedInventory)에 남긴 쓸 수 있는 소모품 (M3-4). 같은 ItemId는 한 줄 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FItemStack> KeptItems;

	/** 잃은 아이템 (사망: 배낭 + 퀵슬롯). 같은 ItemId는 한 줄로 합친다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FItemStack> LostItems;

	/** 창고에 들어오며 해금된 제작식 수 (제작서, UTownSubsys::AddTownItems 반환값) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	int32 UnlockedRecipeCount = 0;

	/** 룬 해금률 변화 (귀환만, 룬마다 한 줄) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FRuneUnlockChange> RuneUnlocks;

	/** 이번 지도(새 지도 또는 들고 간 보관 지도)를 잃었다 (사망) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bMapLost = false;

	/** 소실 판정으로 잃은 무기 (무효면 잃지 않음). 낀 영구 룬(PermanentRunes)도 함께 잃었다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FWeaponInstance LostWeapon;

	/** 소실 판정으로 잃은 방어구 (무효면 잃지 않음) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FArmorInstance LostArmor;

	/** 보유 무기가 0개가 되어 구출용 무기(UEquipmentDS::RescueWeapon)를 지급했다 (README 6.3 소프트락 방지) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	bool bRescueWeaponGranted = false;

	/** 이번 귀환으로 완료한 의뢰 (M3-1). 결과창 의뢰 구역과 완료 화면이 읽는다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition", meta = (AllowedTypes = "Quest"))
	TArray<FPrimaryAssetId> CompletedQuests;

	/** 의뢰 보상으로 창고에 넣은 아이템 (RecoveredItems와 따로, 같은 ItemId는 한 줄) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FItemStack> QuestRewardItems;

	/** 의뢰 완료금 합 (귀환 즉시 거점 골드에 더했다) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	int32 QuestRewardGold = 0;

	/** 의뢰 보상으로 영구 해금한 룬 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition", meta = (AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> QuestRewardRunes;
};
