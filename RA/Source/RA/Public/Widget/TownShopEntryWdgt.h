#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownShopEntryWdgt.generated.h"

class UButton;
class UImage;
class UItemDefinitionDA;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTownShopEntryBuySignature, int32, EntryIndex);

/**
 * 상점 진열 한 줄 (M2-3, WBP_Town_ShopEntry, 본문 T028).
 * - SetEntry(번호, 정의, 가격, 해금됨, 필요 지출, 보유 수, 살 수 있음):
 *   Icon·NameText(정의 DisplayName)·DescriptionText(정의 Description, 있으면)·PriceText = PriceFormat {Price}·OwnedText = OwnedFormat {Owned}.
 *   해금되지 않았으면 LockedPanel(있으면)을 보이고 LockedText = LockedFormat {Required}, BuyButton 비활성.
 *   해금됐으면 LockedPanel 숨김, BuyButton 활성 = 살 수 있음(골드·거점 한가함).
 * - BuyButton 클릭 → OnBuyClicked(번호).
 */
UCLASS(Abstract)
class RA_API UTownShopEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEntry(int32 InIndex, const UItemDefinitionDA* Definition, int32 Price, bool bUnlocked, int32 RequiredSpent, int32 OwnedCount, bool bCanBuy);

	UPROPERTY(BlueprintAssignable, Category = "Town")
	FTownShopEntryBuySignature OnBuyClicked;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PriceText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OwnedText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LockedPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LockedText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BuyButton;

	/** {Price} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PriceFormat = NSLOCTEXT("Town", "ShopPrice", "{Price}G");

	/** {Owned} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText OwnedFormat = NSLOCTEXT("Town", "ShopOwned", "Owned {Owned}");

	/** {Required} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText LockedFormat = NSLOCTEXT("Town", "ShopLocked", "Unlocks at {Required}G spent");

private:
	UFUNCTION()
	void HandleBuyClicked();

	int32 EntryIndex = INDEX_NONE;
};
