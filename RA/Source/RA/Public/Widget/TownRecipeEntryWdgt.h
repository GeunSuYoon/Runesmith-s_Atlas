#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystem/TownSubsys.h"
#include "TownRecipeEntryWdgt.generated.h"

class UButton;
class UImage;
class URecipeDefinitionDA;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTownRecipeEntryClickedSignature, int32, EntryIndex);

/**
 * 대장간 제작식 한 줄 (M2-3, WBP_Town_RecipeEntry, 본문 T028).
 * - SetEntry(번호, 제작식, 막힌 이유, 보관함 재료 보유 수(Materials와 같은 순서)):
 *   Icon = GetIconSafe, NameText = GetDisplayNameSafe, GradeText = 등급 이름·색(UEquipmentDS::FindGrade, 룬이면 숨김),
 *   GoldText = GoldFormat {Gold}, MaterialsText = 재료마다 MaterialFormat {Name} {Have} {Need}를 줄바꿈으로 이은 것,
 *   ReasonText = 막힌 이유 문구(None이면 숨김; 문구는 ReasonTexts[이유], 없으면 숨김), CraftButton 활성 = 이유 None.
 * - CraftButton 클릭 → OnCraftClicked(번호).
 */
UCLASS(Abstract)
class RA_API UTownRecipeEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEntry(int32 InIndex, const URecipeDefinitionDA* Recipe, ECraftBlockReason Reason, const TArray<int32>& MaterialHave);

	UPROPERTY(BlueprintAssignable, Category = "Town")
	FTownRecipeEntryClickedSignature OnCraftClicked;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GradeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaterialsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReasonText;

	/** 결과물 보유 수(UTownSubsys::GetOwnedCraftOutputCount, OwnedFormat). M2-7 사용자 요청 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OwnedText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CraftButton;

	/** {Gold} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText GoldFormat = NSLOCTEXT("Town", "RecipeGold", "{Gold}G");

	/** {Name} {Have} {Need} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText MaterialFormat = NSLOCTEXT("Town", "RecipeMaterial", "{Name} {Have}/{Need}");

	/** {Count} — 결과물 보유 수 */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText OwnedFormat = NSLOCTEXT("Town", "RecipeOwned", "보유 {Count}");

	/** 막힌 이유별 문구 */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	TMap<ECraftBlockReason, FText> ReasonTexts;

private:
	UFUNCTION()
	void HandleCraftClicked();

	int32 EntryIndex = INDEX_NONE;
};
