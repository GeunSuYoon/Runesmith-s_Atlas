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

	/** {Dungeon} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText LabelFormat = NSLOCTEXT("Town", "DepartNew", "{Dungeon} 새 지도로 출정");

private:
	UFUNCTION()
	void HandleDepartClicked();

	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;
};
