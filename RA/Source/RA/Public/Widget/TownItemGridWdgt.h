#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/ItemDefinitionDA.h"
#include "TownItemGridWdgt.generated.h"

class UButton;
class UPanelWidget;
class UShopDefinitionDA;
class UTextBlock;
class UWidgetTree;
class UTownItemEntryWdgt;
class UWidget;

/** 목록에 보일 아이템 묶음 */
UENUM(BlueprintType)
enum class ETownItemSource : uint8
{
	/** 거점 보관함 FTownState::TownItems */
	TownItems,
	/** 출정 준비 칸 FTownState::PreparedLoadout (칸 순서) */
	PreparedLoadout,
};

/** 줄 버튼이 하는 일 */
UENUM(BlueprintType)
enum class ETownItemAction : uint8
{
	/** 버튼 없음 (창고 보기) */
	None,
	/** 1개 판매: UTownSubsys::SellItem(Shop, Id, 1). 가격 = SellPrice. SellPrice 0이면 버튼 비활성 */
	Sell,
	/** 1개 준비 칸으로: UTownSubsys::PrepareLoadoutItem(Id, 1) */
	Prepare,
	/** 준비 칸에서 1개 되돌리기: UTownSubsys::UnprepareLoadoutSlot(번호, 1). Source = PreparedLoadout일 때만 */
	Unprepare,
};

/** 분류 탭 하나 (M3-4). Categories가 비면 "전체" */
USTRUCT(BlueprintType)
struct RA_API FTownItemCategoryTab
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<EItemCategory> Categories;
};

/**
 * 거점 아이템 목록 (M2-3, WBP_Town_ItemGrid, 본문 T027). 창고 [재료·부산물] 탭(보기), 상점 판매(Sell), 출정 준비(Prepare / Unprepare)가 같이 쓴다.
 * 설정은 WBP에 놓인 인스턴스의 값(Source·Action·CategoryFilter)으로 정한다(인스턴스마다 다르게 둔다).
 *
 * 동작 계약
 * - NativeConstruct: OnTownStateChanged 구독 → Refresh.
 * - Refresh: Source 목록 중 CategoryFilter(비면 전부)에 드는 묶음마다 EntryClass 줄 하나(줄은 다시 쓰고 수가 바뀔 때만 만들거나 지운다).
 *   줄: SetEntry(원래 목록의 번호, 묶음, 정의, 가격 = Action이 Sell이면 SellPrice 아니면 0),
 *       SetAction(액션 라벨(None이면 빈 글자), 활성 = UTownSubsys::CanUseTown && (Sell이면 Shop·SellPrice > 0)).
 *   EmptyNotice는 줄이 0개일 때만 보인다. CountValue(있으면) = 줄 수.
 * - 줄 클릭 → Action에 맞는 UTownSubsys 함수(위 열거형 주석).
 * - SetShop(상점): Sell에 쓸 상점. UTownShopWdgt가 OnFacilitySet에서 부른다.
 * - 분류 탭 (M3-4, 사용자 요청: 판매 실수 방지·창고 분류): CategoryTabContainer(선택)가 있고 bShowCategoryTabs면 CategoryTabs 중
 *   CategoryFilter와 겹치는 탭마다 버튼을 만든다(겹치는 분류 탭이 하나 이하면 탭 줄을 숨긴다). 고른 탭의 분류만 보인다(고른 탭 버튼은 비활성).
 *   Sell이면 "전체" 탭(Categories 비움)을 만들지 않아 처음부터 한 분류만 보인다.
 * - 일괄 판매 (M3-4): Sell이고 bShowSellAll이면 탭 줄 끝에 SellAllFormat 버튼 → 보관함에서 SellAllCategories(기본 부산물) 아이템을
 *   SellPrice > 0인 것만 모두 판다(UTownSubsys::SellItem). 팔 것이 없으면 비활성.
 * - Prepare(인벤토리로)는 소비 분류만 버튼이 보이고, 그 밖의 아이템은 버튼을 숨긴다.
 */
UCLASS(Abstract)
class RA_API UTownItemGridWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UTownItemGridWdgt(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

	void SetShop(const UShopDefinitionDA* InShop);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> EntryContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyNotice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountValue;

	/** 분류 탭·일괄 판매 버튼을 만들어 넣을 줄 (선택, M3-4) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> CategoryTabContainer;

	UPROPERTY(EditAnywhere, Category = "Town|Category")
	bool bShowCategoryTabs = true;

	/** 분류 탭. 기본 전체·소모품·재료·부산물·제작서 */
	UPROPERTY(EditAnywhere, Category = "Town|Category")
	TArray<FTownItemCategoryTab> CategoryTabs;

	/** 분류 탭·일괄 판매 버튼 글자 크기와 안쪽 여백 (M3-4: 기본 글꼴 24가 너무 컸다) */
	UPROPERTY(EditAnywhere, Category = "Town|Tabs", meta = (ClampMin = "6"))
	int32 CategoryTabFontSize = 12;

	UPROPERTY(EditAnywhere, Category = "Town|Tabs")
	FMargin CategoryTabPadding = FMargin(8.f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Town|Category")
	bool bShowSellAll = true;

	/** 일괄 판매할 분류 (기본 부산물) */
	UPROPERTY(EditAnywhere, Category = "Town|Category")
	TArray<EItemCategory> SellAllCategories;

	/** 일괄 판매 버튼 문구. {Gold} = 받을 골드 */
	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText SellAllFormat = NSLOCTEXT("Town", "SellAll", "부산물 모두 팔기 ({Gold}G)");

	/** 줄 위젯 (WBP_Town_ItemEntry) */
	UPROPERTY(EditAnywhere, Category = "Town")
	TSubclassOf<UTownItemEntryWdgt> EntryClass;

	UPROPERTY(EditAnywhere, Category = "Town")
	ETownItemSource Source = ETownItemSource::TownItems;

	UPROPERTY(EditAnywhere, Category = "Town")
	ETownItemAction Action = ETownItemAction::None;

	/** 보일 분류. 비우면 전부 (출정 준비 = Consumable) */
	UPROPERTY(EditAnywhere, Category = "Town")
	TArray<EItemCategory> CategoryFilter;

	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText SellLabel = NSLOCTEXT("Town", "ItemSell", "판매");

	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText PrepareLabel = NSLOCTEXT("Town", "ItemPrepare", "인벤토리로");

	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText UnprepareLabel = NSLOCTEXT("Town", "ItemUnprepare", "창고로");

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleEntryAction(int32 EntryIndex);

public:
	/**
	 * 작은 탭 버튼 하나를 Parent 끝에 만든다(UButton + UTextBlock, 글자 FontSize, 버튼 안쪽 Padding, 부모 칸 사이 여백 2).
	 * 분류 탭(이 클래스·UTownStorageSlotsWdgt)이 같이 쓴다. OutText로 글자 블록을 돌려준다
	 */
	static UButton* AddTabButton(UWidgetTree* Tree, UPanelWidget* Parent, const FText& Label, int32 FontSize, const FMargin& Padding, UTextBlock** OutText = nullptr);

private:
	/** 탭 버튼을 만든다(한 번). 보일 탭 번호는 VisibleTabs */
	void BuildCategoryTabs();

	/** 지금 보일 분류 (비면 전부) */
	bool PassesCategory(const UItemDefinitionDA* Definition) const;

	/** 일괄 판매로 받을 골드 */
	int32 GetSellAllGold() const;

	UFUNCTION()
	void HandleTabClicked();

	UFUNCTION()
	void HandleSellAllClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> TabButtons;

	TArray<int32> VisibleTabs;
	int32 SelectedTab = 0;
	bool bTabsBuilt = false;

	UPROPERTY(Transient)
	TObjectPtr<UButton> SellAllButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SellAllText;

	UPROPERTY(Transient)
	TObjectPtr<const UShopDefinitionDA> Shop;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownItemEntryWdgt>> Entries;
};
