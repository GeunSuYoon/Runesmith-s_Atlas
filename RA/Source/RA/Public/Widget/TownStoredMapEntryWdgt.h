#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/ExpeditionData.h"
#include "TownStoredMapEntryWdgt.generated.h"

class UButton;
class UExpeditionSubsys;
class UTextBlock;

/**
 * 거점 화면의 보관 지도 한 장 (WBP_Town_StoredMapEntry). UTownScreenWdgt::RefreshStoredMaps가 만들고 SetStoredMap으로 값을 넣는다.
 * 버튼은 UExpeditionSubsys를 직접 부르고, 바뀐 상태는 OnTownStateChanged → UTownScreenWdgt::Refresh로 돌아온다.
 */
UCLASS(Abstract)
class RA_API UTownStoredMapEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * 지도 ID를 기억하고 InfoText = InfoFormat {Dungeon} {MapSeed} {Cells} {Marks} {OpenedWalls} {WallGold} {Total}
	 * ({Dungeon} = UDungeonDefinitionDA::GetDisplayNameSafe(Map.Dungeon)). DepartButton은 bCanDepart일 때만 켠다.
	 */
	void SetStoredMap(const FStoredMap& Map, const FMapValuation& Value, bool bCanDepart);

	const FGuid& GetMapId() const { return MapId; }

protected:
	/** 버튼 OnClicked 연결 */
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> InfoText;

	/** [이 지도로 출정] → UExpeditionSubsys::StartExpeditionWithStoredMap(MapId) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DepartButton;

	/** [판매] → UExpeditionSubsys::SellStoredMap(MapId) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SellButton;

	/** {Dungeon} {MapSeed} {Cells} {Marks} {OpenedWalls} {WallGold} {Total} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText InfoFormat = NSLOCTEXT("Town", "StoredMap", "{Dungeon} (시드 {MapSeed}) 칸 {Cells} · 표식 {Marks} · 부순 벽 {OpenedWalls} ({WallGold}G) · {Total}G");

private:
	UExpeditionSubsys* GetExpeditionSubsys() const;

	UFUNCTION()
	void HandleDepartClicked();

	UFUNCTION()
	void HandleSellClicked();

	FGuid MapId;
};
