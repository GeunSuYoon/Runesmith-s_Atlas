#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownDepartEntryWdgt.generated.h"

class UButton;
class UDungeonDefinitionDA;
class UTextBlock;

/**
 * 거점 화면의 [<던전> 새 지도로 출정] 항목 (WBP_Town_DepartEntry). UTownScreenWdgt::BuildDepartEntries가 던전마다 하나 만든다.
 * 누르면 UExpeditionSubsys::StartNewExpedition(Dungeon.LoadSynchronous())을 부른다.
 */
UCLASS(Abstract)
class RA_API UTownDepartEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 던전을 기억하고 LabelText = LabelFormat {Dungeon} (UDungeonDefinitionDA::GetDisplayNameSafe) */
	void SetDungeon(const TSoftObjectPtr<UDungeonDefinitionDA>& InDungeon);

	/** DepartButton을 켜거나 끈다 (UExpeditionSubsys::CanDepart) */
	void SetCanDepart(bool bCanDepart);

protected:
	/** 버튼 OnClicked 연결 */
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DepartButton;

	/** 버튼 안의 글자 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	/** {Dungeon}, {Cost} = 가격이 있으면 PriceFormat, 무료면 FreeText (2026-12-03 새 지도 유료화) */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText LabelFormat = NSLOCTEXT("Town", "DepartNewCost", "{Dungeon} 새 지도로 출정 {Cost}");

	/** {Price} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PriceFormat = NSLOCTEXT("Town", "DepartNewPrice", "({Price}G)");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText FreeText = NSLOCTEXT("Town", "DepartNewFree", "(무료)");

private:
	UFUNCTION()
	void HandleDepartClicked();

	/** UExpeditionSubsys::GetNewMapPrice (화면 미리보기에서는 0) */
	int32 GetPrice() const;

	void RefreshLabel(int32 Price);

	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;
};
