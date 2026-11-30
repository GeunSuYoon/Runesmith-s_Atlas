#pragma once

#include "CoreMinimal.h"
#include "Widget/TownFacilityWdgt.h"
#include "TownForgeWdgt.generated.h"

class UPanelWidget;
class UTextBlock;
class UTownRecipeEntryWdgt;
class UWidget;

/**
 * 대장간 화면 (M2-3, WBP_Town_Forge, 본문 T028). README 6.2 "무기 / 방어구 / 영구 룬 제작 (공용 레시피)".
 *
 * 동작 계약
 * - RefreshFacility: GoldValue = 골드. RecipeIds = UTownSubsys::GetVisibleRecipes.
 *   RecipeList ← 제작식마다 EntryClass 줄 SetEntry(번호, 정의, GetCraftBlockReason, 재료별 GetTownItemCount)(줄은 다시 쓴다).
 *   EmptyNotice는 제작식이 0개일 때만 보인다.
 * - 줄 클릭(번호) → UTownSubsys::Craft(RecipeIds[번호]). 성공하면 OnCrafted(제작식)(BP 연출).
 * - 결과물은 창고 [무기]·[방어구]·[룬] 탭에서 본다(장착은 바꾸지 않는다).
 */
UCLASS(Abstract)
class RA_API UTownForgeWdgt : public UTownFacilityWdgt
{
	GENERATED_BODY()

public:
	virtual void RefreshFacility() override;

protected:
	/** 제작 성공 직후 (BP 연출: 소리·반짝임) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Town")
	void OnCrafted(FPrimaryAssetId RecipeId);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldValue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> RecipeList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyNotice;

	/** 제작식 줄 (WBP_Town_RecipeEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownRecipeEntryWdgt> EntryClass;

private:
	UFUNCTION()
	void HandleCraftClicked(int32 EntryIndex);

	TArray<FPrimaryAssetId> RecipeIds;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownRecipeEntryWdgt>> Entries;
};
