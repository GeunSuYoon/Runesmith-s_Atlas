#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownScreenWdgt.generated.h"

class UButton;
class UExpeditionSubsys;
class UPanelWidget;
class UTextBlock;
class UTownDepartEntryWdgt;
class UTownStoredMapEntryWdgt;
class UWidget;

/**
 * 거점 화면 (M1-4). WBP_Town_Screen이 이 클래스를 부모로 위젯 트리를 미리 만들어 둔다.
 * 위젯은 UExpeditionSubsys만 읽고 부른다. 정보가 바뀔 때(UExpeditionSubsys::OnTownStateChanged)만 Refresh로 고친다.
 *
 * 화면 구성 (위젯 트리 이름)
 * 1. 머리: 제목(WBP의 고정 글자), GoldText = GoldFormat {Gold}
 * 2. 정산 대기: PendingSection(HasPendingResult일 때만 보임) 안에 PendingText = PendingFormat,
 *    SellPendingButton(SellPendingMap), StorePendingButton(StorePendingMap, CanStoreMap이 false면 끔), StorageFullNotice(보관함이 가득 차면 보임)
 * 3. 보관 지도: StoredMapList 안에 지도 한 장 = UTownStoredMapEntryWdgt 하나. 없으면 EmptyStorageNotice 보임
 * 4. 새 지도로 출정: DepartList 안에 UExpeditionDS::ExpeditionDungeons 하나 = UTownDepartEntryWdgt 하나
 *
 * 흐름
 * - NativeConstruct: 버튼 OnClicked 연결 → BuildDepartEntries(설정은 실행 중에 바뀌지 않으므로 한 번만) → OnTownStateChanged 구독 → Refresh
 * - 버튼·항목 → UExpeditionSubsys 함수 → OnTownStateChanged → Refresh
 * - NativeDestruct: 구독 해제
 */
UCLASS(Abstract)
class RA_API UTownScreenWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 서브시스템 상태로 화면 값을 고친다(RefreshGold → RefreshPending → RefreshStoredMaps → RefreshDepartEntries). 서브시스템이 없으면 아무것도 하지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ---- 위젯 트리 (WBP_Town_Screen에서 같은 이름으로 만든다) ----

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> GoldText;

	/** 정산 대기 구역 전체. 정산 대기가 없으면 Collapsed */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PendingSection;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PendingText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SellPendingButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StorePendingButton;

	/** 보관함이 가득 찼다는 안내 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StorageFullNotice;

	/** 보관 지도 항목을 담는 패널 (VerticalBox 등) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> StoredMapList;

	/** 보관한 지도가 없다는 안내 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyStorageNotice;

	/** 새 지도로 출정 항목을 담는 패널 (VerticalBox 등) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> DepartList;

	// ---- 설정 ----

	/** 보관 지도 한 장의 항목 위젯 (WBP_Town_StoredMapEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownStoredMapEntryWdgt> StoredMapEntryClass;

	/** 새 지도로 출정 항목 위젯 (WBP_Town_DepartEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownDepartEntryWdgt> DepartEntryClass;

	// ---- 문구 (FText::Format 인자 이름은 주석대로) ----

	/** {Gold} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText GoldFormat = NSLOCTEXT("Town", "Gold", "골드: {Gold}");

	/** {Dungeon} {MapSeed} {Cells} {CellGold} {Marks} {MarkGold} {OpenedWalls} {WallGold} {Quest} {Total} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PendingFormat = NSLOCTEXT("Town", "Pending", "{Dungeon} (시드 {MapSeed})\n칸 {Cells}개 = {CellGold}G, 표식 {Marks}개 = {MarkGold}G, 부순 벽 {OpenedWalls}개 = {WallGold}G, 의뢰 {Quest}G\n판매가 {Total}G");

private:
	UExpeditionSubsys* GetExpeditionSubsys() const;

	// Refresh가 순서대로 부른다
	void RefreshGold(const UExpeditionSubsys& Expedition);
	void RefreshPending(const UExpeditionSubsys& Expedition);
	/**
	 * 보관 지도 수만큼 StoredMapEntries를 맞추고(모자라면 만들어 StoredMapList에 더하고, 남으면 빼서 지운다) 항목마다 SetStoredMap.
	 * 항목 위젯은 다시 쓴다.
	 */
	void RefreshStoredMaps(const UExpeditionSubsys& Expedition);
	/** DepartEntries마다 SetCanDepart(CanDepart) */
	void RefreshDepartEntries(const UExpeditionSubsys& Expedition);

	/** UExpeditionDS::ExpeditionDungeons마다 DepartEntryClass 항목을 만들어 DepartList에 넣고 SetDungeon. NativeConstruct에서 한 번 */
	void BuildDepartEntries();

	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleSellPendingClicked();

	UFUNCTION()
	void HandleStorePendingClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownStoredMapEntryWdgt>> StoredMapEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownDepartEntryWdgt>> DepartEntries;
};
