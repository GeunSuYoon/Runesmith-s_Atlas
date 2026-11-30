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

	/** 의뢰 완료금. M3-1(의뢰) 전까지는 항상 0 */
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

	/** 영구 해금된 룬 ID ("Rune:DA_Rune_..."). 대장간 룬 제작 조건 (README 5장). 해금률 누적은 M2-6 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FPrimaryAssetId> UnlockedRunes;

	/** 상점별 누적 지출 골드 (키 = 상점 ID "Shop:DA_Shop_..."). 진열 해금에 쓴다 (2026-11-30 사용자 결정) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TMap<FPrimaryAssetId, int32> ShopSpent;

	/**
	 * 다음 출정 준비물 (M2-3). 보관함(TownItems)에서 옮겨 둔 것이고, 출정하면 FExpeditionLaunch::Loadout으로 넘어가 비워진다.
	 * 칸 하나 = FItemStack 하나(아이템 MaxStack까지), 칸 수는 UTownSubsys::GetLoadoutCapacity.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<FItemStack> PreparedLoadout;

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

	/** 출정 준비물(소비템 등). 던전에서 UInventoryComp::BeginPlay가 배낭에 넣는다. 거점 상점·보관함(M2-3)이 채운다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	TArray<FItemStack> Loadout;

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

	/** 귀환한 순간의 배낭·안전 주머니 (M2-5에서 기록만 한다. 부산물 자동 판매·거점 자산 이동은 M2-6 정산) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Expedition")
	FInventorySnapshot Inventory;
};
