#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/ItemDefinitionDA.h"
#include "TownItemGridWdgt.generated.h"

class UPanelWidget;
class UShopDefinitionDA;
class UTextBlock;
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
 */
UCLASS(Abstract)
class RA_API UTownItemGridWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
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
	FText SellLabel = NSLOCTEXT("Town", "ItemSell", "Sell");

	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText PrepareLabel = NSLOCTEXT("Town", "ItemPrepare", "Pack");

	UPROPERTY(EditAnywhere, Category = "Town|Text")
	FText UnprepareLabel = NSLOCTEXT("Town", "ItemUnprepare", "Unpack");

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleEntryAction(int32 EntryIndex);

	UPROPERTY(Transient)
	TObjectPtr<const UShopDefinitionDA> Shop;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownItemEntryWdgt>> Entries;
};
