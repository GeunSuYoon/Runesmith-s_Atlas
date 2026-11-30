#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShopDefinitionDA.generated.h"

/** 상점 진열 한 줄 */
USTRUCT(BlueprintType)
struct RA_API FShopEntry
{
	GENERATED_BODY()

	/** 파는 아이템. 가격은 그 아이템의 BuyPrice(개당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop", meta = (AllowedTypes = "Item"))
	FPrimaryAssetId ItemId;

	/**
	 * 이 상점에서 누적으로 쓴 골드(FTownState::ShopSpent[이 상점])가 이 값 이상이면 살 수 있다(2026-11-30 사용자 결정:
	 * 거래를 많이 할수록 살 수 있는 물품이 늘어난다). 0이면 처음부터.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "0"))
	int32 RequiredSpent = 0;
};

/**
 * 상점 하나 = 에셋 하나 (M2-3, 2026-11-30 사용자 결정). 에셋 타입 "Shop", 이름 DA_Shop_<이름>.
 * 거점 맵의 상점 시설(ATownFacilityAct::FacilityData)이 가리킨다. 코드에 상점·아이템 이름이 없다.
 *
 * - 구매: Entries 순서대로 진열. 해금 조건은 FShopEntry::RequiredSpent(이 상점 누적 지출).
 *   산 물건은 거점 보관함(FTownState::TownItems)에 들어간다. (UTownSubsys::BuyItem)
 * - 판매: bBuysItems면 보관함 아이템(SellPrice > 0), bBuysEquipment면 장착하지 않은 무기·방어구와 보유 영구 룬을 산다.
 *   장비·룬 판매가 = 제작가 × UTownDS::EquipmentSellRatio. (UTownSubsys::Sell*)
 * - 판매로 받은 골드는 누적 지출에 들어가지 않는다(쓴 돈만 센다).
 */
UCLASS(BlueprintType)
class RA_API UShopDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 누적 지출 Spent에서 살 수 있는 줄인가 (Spent >= RequiredSpent) */
	static bool IsEntryUnlocked(const FShopEntry& Entry, int32 Spent) { return Spent >= Entry.RequiredSpent; }

	/** Spent보다 큰 RequiredSpent 중 가장 작은 값(다음 진열이 늘어나는 지출). 없으면 -1 */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetNextUnlockSpent(int32 Spent) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** 진열 (순서대로 보인다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	TArray<FShopEntry> Entries;

	/** 보관함 아이템(재료·부산물·남는 제작서 등)을 사들이는가 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	bool bBuysItems = true;

	/** 장착하지 않은 무기·방어구와 보유 영구 룬을 사들이는가 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	bool bBuysEquipment = true;
};
