#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/InventoryData.h"
#include "TownItemEntryWdgt.generated.h"

class UButton;
class UImage;
class UItemDefinitionDA;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTownItemEntryActionSignature, int32, EntryIndex);

/**
 * 거점 아이템 한 줄 (M2-3, WBP_Town_ItemEntry, 본문 T027). UTownItemGridWdgt가 만든다.
 * - SetEntry(번호, 묶음, 정의, 가격): Icon(정의 아이콘, 없으면 숨김)·NameText(정의 DisplayName, 정의가 없으면 ID 이름)·CountText("×n").
 *   PriceText는 가격 > 0이면 PriceFormat {Price}로 보이고 아니면 숨긴다.
 * - SetAction(라벨, 활성): 라벨이 비어 있으면 ActionButton을 숨긴다(보기 전용). 아니면 ActionLabel = 라벨, 활성 설정.
 * - ActionButton 클릭 → OnActionClicked(번호).
 */
UCLASS(Abstract)
class RA_API UTownItemEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEntry(int32 InIndex, const FItemStack& Stack, const UItemDefinitionDA* Definition, int32 Price);

	void SetAction(const FText& Label, bool bEnabled);

	UPROPERTY(BlueprintAssignable, Category = "Town")
	FTownItemEntryActionSignature OnActionClicked;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PriceText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ActionButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActionLabel;

	/** {Count} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText CountFormat = NSLOCTEXT("Town", "ItemCount", "×{Count}");

	/** {Price} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PriceFormat = NSLOCTEXT("Town", "ItemPrice", "{Price}G");

private:
	UFUNCTION()
	void HandleActionClicked();

	int32 EntryIndex = INDEX_NONE;
};
