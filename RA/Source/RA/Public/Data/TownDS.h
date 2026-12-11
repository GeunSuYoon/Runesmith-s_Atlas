#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Data/InventoryData.h"
#include "TownDS.generated.h"

class UDataTable;

/**
 * 거점 경제 설정 (M2-3). 프로젝트 설정 > Game > Town (Config/DefaultGame.ini의 [/Script/RA.TownDS]).
 * 상점 진열은 상점 정의(UShopDefinitionDA), 제작식은 URecipeDefinitionDA, 아이템 가격은 UItemDefinitionDA에 둔다.
 *
 * - 새 게임: StartingUnlockedRunes → FTownState::UnlockedRunes(UExpeditionSubsys::Initialize).
 *   bGrantTestItems(Shipping 제외)면 UTownSubsys::Initialize가 TestTownItems를 AddTownItems로 넣는다(제작서는 해금으로 바뀐다)(귀환 정산 M2-6 전에 대장간·상점 판매를 시험하기 위한 것).
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Town"))
class RA_API UTownDS : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UTownDS();

	/** 장비·영구 룬 판매가 = 제작가 × 이 값 (README 6.2: 40~50%) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0", ClampMax = "1"))
	float EquipmentSellRatio = 0.45f;

	/** 출정 준비 칸 기본 수 (탐사 배낭 기본 칸과 같게 둔다). 장착 방어구의 BackpackSlotBonus를 더한다 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loadout", meta = (ClampMin = "0"))
	int32 LoadoutBaseSlots = 6;

	/** 거점 인벤토리 안전 주머니 기본 칸 수 (탐사 배낭 기본 칸과 같게). 장착 방어구의 SafePouchSlotBonus를 더한다 (M3-4) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loadout", meta = (ClampMin = "0"))
	int32 CarriedSafePouchSlots = 1;

	/** 거점 인벤토리 퀵슬롯 칸 수 (탐사 배낭 QuickSlotCount와 같게, M3-4) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loadout", meta = (ClampMin = "0"))
	int32 CarriedQuickSlots = 3;

	/** 룬 제작법 해금률 테이블 (행 구조 FRuneUnlockRow, 행 이름 = 룬 에셋 이름). 무사 귀환 때 UTownSubsys::AddRuneUnlockProgress가 읽는다 (M2-6) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Unlock", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.RuneUnlockRow"))
	TSoftObjectPtr<UDataTable> RuneUnlockTable;

	/** 새 게임에 해금된 룬 (README 5장: 파쇄) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Start", meta = (AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> StartingUnlockedRunes;

	/** 개발용: 새 게임에 TestTownItems를 거점 보관함에 넣는다 (Shipping 빌드에서는 무시) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test")
	bool bGrantTestItems = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test", meta = (EditCondition = "bGrantTestItems"))
	TArray<FItemStack> TestTownItems;
};
