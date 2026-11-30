#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownHUDWdgt.generated.h"

class UButton;
class UExpeditionSubsys;
class UTextBlock;
class UWidget;

/**
 * 거점 맵 HUD (M2-3, WBP_Town_HUD, 본문 T027). 거점 PC BP의 ARAPC::HUDWidgetClasses로 늘 떠 있다.
 * 골드와 정산 대기(귀환한 이번 출정 지도의 판매/보관)를 보여 준다. 정산 대기가 끝나야 출정할 수 있다(UExpeditionSubsys::CanDepart).
 * 라벨은 WBP, C++는 값만. 문구 형식은 UTownScreenWdgt와 같다(그 클래스는 M1-4 거점 화면이라 테스트 006~008용으로 남긴다).
 *
 * 동작 계약
 * - NativeConstruct: SellPendingButton → SellPendingMap, StorePendingButton → StorePendingMap, OnTownStateChanged 구독 → Refresh.
 * - NativeDestruct: 구독 해제.
 * - Refresh: GoldValue = 골드 숫자. PendingSection은 HasPendingResult일 때만 Visible(아니면 Collapsed).
 *   PendingText = PendingFormat(EvaluatePendingMap, 던전 이름은 UDungeonDefinitionDA::GetDisplayNameSafe).
 *   StorePendingButton 활성 = CanStoreMap, StorageFullNotice는 !CanStoreMap일 때만 보인다.
 * - 이 위젯은 화면 가장자리에 있고 PendingSection 밖은 마우스를 받지 않게 WBP에서 HitTestInvisible로 둔다.
 */
UCLASS(Abstract)
class RA_API UTownHUDWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> GoldValue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PendingSection;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PendingText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SellPendingButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StorePendingButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StorageFullNotice;

	/** {Dungeon} {MapSeed} {Cells} {CellGold} {Marks} {MarkGold} {OpenedWalls} {WallGold} {Quest} {Total} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PendingFormat = NSLOCTEXT("Town", "HUDPending", "{Dungeon} (Seed {MapSeed})\nCells {Cells} = {CellGold}G, Marks {Marks} = {MarkGold}G, Walls {OpenedWalls} = {WallGold}G, Quest {Quest}G\nSale price {Total}G");

private:
	UExpeditionSubsys* GetExpeditionSubsys() const;

	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleSellPendingClicked();

	UFUNCTION()
	void HandleStorePendingClicked();
};
