#pragma once

#include "CoreMinimal.h"
#include "Widget/TownFacilityWdgt.h"
#include "TownShopWdgt.generated.h"

class UButton;
class UPanelWidget;
class UShopDefinitionDA;
class UTextBlock;
class UTownItemGridWdgt;
class UTownSellEntryWdgt;
class UTownShopEntryWdgt;
class UWidget;
class UWidgetSwitcher;

/**
 * 상점 화면 (M2-3, WBP_Town_Shop, 본문 T028). 상점 시설의 FacilityData = UShopDefinitionDA.
 * 탭 2개: 구매(BuyTab) / 판매(SellTab). PageSwitcher 자식 0 = 구매 페이지, 1 = 판매 페이지.
 *
 * 동작 계약
 * - OnFacilitySet: Shop = Cast<UShopDefinitionDA>(GetFacilityData()) (없으면 경고 로그, 빈 화면). ItemSellGrid(있으면)->SetShop(Shop).
 *   BuyTabButton·SellTabButton → PageSwitcher 0/1.
 * - RefreshFacility:
 *   GoldValue = 골드, SpentValue = UTownSubsys::GetShopSpent(Shop), NextUnlockValue = Shop->GetNextUnlockSpent(지출)
 *   (-1이면 NextUnlockPanel 숨김).
 *   BuyList ← Shop->Entries마다 BuyEntryClass 줄 SetEntry(번호, 정의, BuyPrice, 해금, RequiredSpent, 보관함 보유 수,
 *     살 수 있음 = CanUseTown && 해금 && BuyPrice > 0 && 골드 ≥ BuyPrice). 정의가 없는 줄은 건너뛰지 말고 숨긴다(번호 유지).
 *   판매 페이지: Shop->bBuysEquipment면 EquipmentSellList ← 장착하지 않은 무기(이름 = 무기 정의 DisplayName, 등급 = UEquipmentDS::FindGrade)·
 *     장착하지 않은 방어구·보유 영구 룬(OwnedRunes, 같은 룬 여러 개면 줄도 여러 개) 순서로 SellEntryClass 줄
 *     SetEntry(번호, 이름, 아이콘, 등급, 색, 판매가 GetWeaponSellPrice 등, 팔 수 있음 = CanUseTown && 가격 > 0).
 *     줄 번호 → (종류, Guid/룬 ID)는 SellTargets에 기억한다. 아니면 EquipmentSellPanel 숨김.
 *     보관함 아이템 판매는 판매 페이지에 놓인 ItemSellGrid(UTownItemGridWdgt, Action Sell)가 스스로 한다. bBuysItems가 false면 숨긴다.
 * - 구매 클릭(번호) → UTownSubsys::BuyItem(Shop, Entries[번호].ItemId, 1).
 * - 판매 클릭(번호) → SellTargets[번호]에 따라 SellWeapon / SellArmor / SellRune.
 * - 줄 위젯은 다시 쓰고 수가 바뀔 때만 만들거나 지운다.
 */
UCLASS(Abstract)
class RA_API UTownShopWdgt : public UTownFacilityWdgt
{
	GENERATED_BODY()

public:
	virtual void RefreshFacility() override;

protected:
	virtual void OnFacilitySet() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> PageSwitcher;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> BuyTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SellTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpentValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NextUnlockPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NextUnlockValue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> BuyList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EquipmentSellPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> EquipmentSellList;

	/** 판매 페이지의 보관함 아이템 판매 목록 (WBP_Town_ItemGrid 인스턴스, Action Sell) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTownItemGridWdgt> ItemSellGrid;

	/** 구매 줄 (WBP_Town_ShopEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownShopEntryWdgt> BuyEntryClass;

	/** 장비·룬 판매 줄 (WBP_Town_SellEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownSellEntryWdgt> SellEntryClass;

private:
	/** 판매 줄이 가리키는 것 */
	struct FSellTarget
	{
		enum class EKind : uint8 { Weapon, Armor, Rune };
		EKind Kind = EKind::Weapon;
		FGuid Id;
		FPrimaryAssetId RuneId;
	};

	UFUNCTION()
	void HandleBuyClicked(int32 EntryIndex);

	UFUNCTION()
	void HandleSellClicked(int32 EntryIndex);

	UFUNCTION()
	void HandleBuyTab();

	UFUNCTION()
	void HandleSellTab();

	UPROPERTY(Transient)
	TObjectPtr<const UShopDefinitionDA> Shop;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownShopEntryWdgt>> BuyEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownSellEntryWdgt>> SellEntries;

	TArray<FSellTarget> SellTargets;
};
