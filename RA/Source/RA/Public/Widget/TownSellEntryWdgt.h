#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownSellEntryWdgt.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTownSellEntryClickedSignature, int32, EntryIndex);

/**
 * 상점 장비·룬 판매 한 줄 (M2-3, WBP_Town_SellEntry, 본문 T028). 무기·방어구·보유 영구 룬 공용.
 * - SetEntry(번호, 이름, 아이콘, 등급 이름, 등급 색, 가격, 팔 수 있음):
 *   NameText·Icon(없으면 숨김)·GradeText(비면 숨김, 색 = 등급 색)·PriceText = PriceFormat {Price}(가격 0이면 NoPriceText).
 *   SellButton 활성 = 팔 수 있음.
 * - SellButton 클릭 → OnSellClicked(번호).
 */
UCLASS(Abstract)
class RA_API UTownSellEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEntry(int32 InIndex, const FText& Name, UTexture2D* InIcon, const FText& GradeName, const FLinearColor& GradeColor, int32 Price, bool bCanSell);

	UPROPERTY(BlueprintAssignable, Category = "Town")
	FTownSellEntryClickedSignature OnSellClicked;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GradeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PriceText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SellButton;

	/** {Price} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PriceFormat = NSLOCTEXT("Town", "SellPrice", "{Price}G");

	/** 제작식이 없어 팔 수 없을 때 */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText NoPriceText = NSLOCTEXT("Town", "SellNoPrice", "Not sellable");

private:
	UFUNCTION()
	void HandleSellClicked();

	int32 EntryIndex = INDEX_NONE;
};
