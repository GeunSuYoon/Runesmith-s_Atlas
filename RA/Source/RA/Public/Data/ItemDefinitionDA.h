#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemDefinitionDA.generated.h"

class UGameplayAbility;
class UTexture2D;

/** 아이템 분류 (README 6.1 거점 보관함 탭·6.2 경제 루프). 정산·보관함 탭이 이 값으로 나눈다 */
UENUM(BlueprintType)
enum class EItemCategory : uint8
{
	/** 적 부산물: 귀환하면 거점 창고에 쌓이고 상점에서 SellPrice로 판다(2026-11-30 사용자 결정, 자동 판매 없음) */
	Byproduct,
	/** 제작 재료(강철 주괴·질긴 가죽·룬 원석) */
	Material,
	/** 소비 아이템: 퀵슬롯으로 쓴다(UseAbility) */
	Consumable,
	/** 무기·방어구 제작서 */
	Recipe,
};

/**
 * 아이템 하나 = 에셋 하나 (M2-5, README 8.1). 에셋 타입 "Item"(DefaultGame.ini PrimaryAssetTypesToScan).
 * 이름은 DA_Item_<이름>. 드롭 테이블(FEnemyDropRow::ItemId)·배낭(FItemStack)은 PrimaryAssetId "Item:DA_Item_<이름>"으로 가리킨다.
 * 코드에 아이템 이름이 없다. 새 부산물·소비템은 이 에셋만 더하면 된다.
 *
 * 무기·방어구는 등급·소켓 같은 인스턴스 값이 있어 이 에셋에 넣지 않는다(M2-2 FWeaponInstance 등).
 */
UCLASS(BlueprintType)
class RA_API UItemDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/**
	 * ItemId로 정의를 찾는다(에셋 매니저 경로 → 동기 로드). 무효·없으면 nullptr.
	 * 배낭 칸 수가 적고 아이템 에셋이 작아 동기 로드로 충분하다.
	 */
	static UItemDefinitionDA* Resolve(const FPrimaryAssetId& ItemId);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	EItemCategory Category = EItemCategory::Byproduct;

	/** 배낭 칸 하나에 쌓이는 최대 개수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 5;

	/** 한 출정에 배낭·안전 주머니를 합쳐 들 수 있는 최대 개수. 0이면 제한 없음 (README 4.3: 조명탄·귀환 부적 1개) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 MaxPerExpedition = 0;

	/** 판매가(골드, 개당). 부산물·재료·남는 제작서 모두 상점 판매(UTownSubsys::SellItem) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 SellPrice = 0;

	/** 상점 구매가(골드, 개당). 0이면 상점에서 팔지 않는다(M2-3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 BuyPrice = 0;

	/** 쓸 수 있는 소모품인지(분류 Consumable + UseAbility). 퀵슬롯 칸에는 이런 아이템만 올라간다(2026-11-30 사용자 결정: 칸 번호는 플레이어가 정한다) */
	bool IsUsableConsumable() const;

	/**
	 * 쓸 때 활성화하는 어빌리티(UItemUseGA 계열 BP). 비우면 쓸 수 없다.
	 * UInventoryComp가 SourceObject = 이 정의로 부여해 활성화하고, 활성화에 성공하면 1개를 소모한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use")
	TSubclassOf<UGameplayAbility> UseAbility;

	/**
	 * UseAbility를 부여할 레벨 (2026-12-03, 회복 물약 등급 차등). 같은 GA·GE를 쓰는 등급별 아이템이 레벨만 다르게 두면
	 * GE의 커브 테이블 값이 그 레벨 열을 읽는다(예: CT_Item_Stat HealPotion.HealRatio 열 1/2/3 = 하급/중급/상급).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "1"))
	int32 UseAbilityLevel = 1;

	/**
	 * 제작서(분류 Recipe)가 해금하는 제작식 (M2-3, 2026-11-30 사용자 결정).
	 * 이 아이템이 거점 보관함에 들어오는 순간(UTownSubsys::AddTownItems) 아직 해금되지 않은 제작식이 있으면 해금하고 아이템은 사라진다.
	 * 모두 이미 해금되어 있으면 보통 아이템처럼 보관함에 쌓인다(상점에 SellPrice로 판다).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe", meta = (AllowedTypes = "Recipe", EditCondition = "Category == EItemCategory::Recipe"))
	TArray<FPrimaryAssetId> UnlockRecipes;
};
