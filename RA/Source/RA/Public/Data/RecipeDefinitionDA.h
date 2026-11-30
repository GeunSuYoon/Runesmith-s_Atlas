#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/EquipmentData.h"
#include "Data/InventoryData.h"
#include "RecipeDefinitionDA.generated.h"

class UTexture2D;

/** 제작식이 만드는 것 (README 6.2 "무기 / 방어구 / 영구 룬 제작, 공용 레시피") */
UENUM(BlueprintType)
enum class ERecipeOutputType : uint8
{
	/** FWeaponInstance 하나 (OutputId = "Weapon:DA_Weapon_<이름>", 등급 = OutputGrade, 영구 룬 칸은 빈 채로) */
	Weapon,
	/** FArmorInstance 하나 (OutputId = "Armor:DA_Armor_<계열>", 등급 = OutputGrade) */
	Armor,
	/** 보유 영구 룬 하나 (OutputId = "Rune:DA_Rune_<이름>", FTownState::OwnedRunes에 더한다. 등급 없음) */
	Rune,
};

/**
 * 대장간 제작식 하나 = 에셋 하나 (M2-3, README 8.1 URecipeDefinitionDA). 에셋 타입 "Recipe", 이름 DA_Recipe_<결과>_<등급>.
 * 무기·방어구·룬이 같은 구조를 쓴다. 코드에 제작식·장비 이름이 없다. 새 등급·장비는 이 에셋만 더한다.
 *
 * 해금 (2026-11-30 사용자 결정)
 * - bUnlockedByDefault면 처음부터 보인다(일반 망치 등).
 * - 아니면 FTownState::UnlockedRecipes에 이 ID가 있어야 한다. 제작서 아이템(UItemDefinitionDA::UnlockRecipes)이 거점 보관함에
 *   들어오는 순간 해금된다(UTownSubsys::AddTownItems). 의뢰 보상(M3-1)도 UTownSubsys::UnlockRecipe를 부른다.
 * - 결과가 룬이면 그 룬도 해금되어 있어야 한다(FTownState::UnlockedRunes, README 5장 "해금된 룬만 제작").
 *
 * 비용 = GoldCost 골드 + Materials(거점 보관함 FTownState::TownItems에서 뺀다).
 * 판매가(상점) = GetCraftValue() × UTownDS::EquipmentSellRatio (README 6.2: 제작가의 40~50%).
 */
UCLASS(BlueprintType)
class RA_API URecipeDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** RecipeId로 정의를 찾는다(에셋 매니저 경로 → 동기 로드). 무효·없으면 nullptr. (본문 T026) */
	static URecipeDefinitionDA* Resolve(const FPrimaryAssetId& RecipeId);

	/** 에셋 매니저에 등록된 모든 제작식 ID (정렬: SortOrder 오름차순, 같으면 ID 이름순). (본문 T026) */
	static TArray<FPrimaryAssetId> GetAllRecipeIds();

	/**
	 * 결과가 (Type, OutputId, Grade)인 제작식을 찾는다. 룬은 Grade를 보지 않는다. 여러 개면 첫 번째. 없으면 nullptr.
	 * 상점 판매가 계산에 쓴다(제작식이 없는 장비는 팔 수 없다). (본문 T026)
	 */
	static URecipeDefinitionDA* FindRecipeForOutput(ERecipeOutputType Type, const FPrimaryAssetId& OutputId, EEquipmentGrade Grade);

	/** 제작가 = GoldCost + Σ(재료 아이템 BuyPrice × 개수). 재료 정의가 없으면 그 줄은 0. (본문 T026) */
	UFUNCTION(BlueprintPure, Category = "Recipe")
	int32 GetCraftValue() const;

	/** 화면 이름: DisplayName이 비어 있지 않으면 그것, 아니면 결과 정의(무기·방어구·룬)의 DisplayName. 다 없으면 에셋 이름. (본문 T026) */
	UFUNCTION(BlueprintPure, Category = "Recipe")
	FText GetDisplayNameSafe() const;

	/** 화면 아이콘: Icon이 있으면 그것, 아니면 결과 정의의 아이콘(없으면 nullptr). (본문 T026) */
	UFUNCTION(BlueprintPure, Category = "Recipe")
	UTexture2D* GetIconSafe() const;

	/** 비우면 결과 정의의 이름을 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	FText DisplayName;

	/** 비우면 결과 정의의 아이콘을 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	TObjectPtr<UTexture2D> Icon;

	/** 대장간 목록 순서 (작을수록 위) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	int32 SortOrder = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Output")
	ERecipeOutputType OutputType = ERecipeOutputType::Weapon;

	/** 만드는 것. OutputType에 맞는 에셋 타입(Weapon / Armor / Rune)의 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Output", meta = (AllowedTypes = "Weapon,Armor,Rune"))
	FPrimaryAssetId OutputId;

	/** 무기·방어구 등급. 룬이면 쓰지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Output", meta = (EditCondition = "OutputType != ERecipeOutputType::Rune"))
	EEquipmentGrade OutputGrade = EEquipmentGrade::Common;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Cost", meta = (ClampMin = "0"))
	int32 GoldCost = 0;

	/** 재료 (거점 보관함에서 뺀다). 같은 아이템을 두 줄에 쓰지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Cost")
	TArray<FItemStack> Materials;

	/** true면 해금 없이 처음부터 제작할 수 있다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Unlock")
	bool bUnlockedByDefault = false;
};
