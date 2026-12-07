#pragma once

#include "CoreMinimal.h"
#include "Widget/TownFacilityWdgt.h"
#include "TownDepartWdgt.generated.h"

class UPanelWidget;
class UTextBlock;
class UTownDepartEntryWdgt;
class UWidget;

/**
 * 출정 화면 (M2-3, WBP_Town_Depart, 본문 T027). 거점 맵의 출정 시설(게시판·문)이 연다.
 * WBP에 미리 놓는 자식: 보관 지도 목록 WBP_Town_StoredMapList(이 지도로 출정), 준비 칸 WBP_Town_ItemGrid(Source PreparedLoadout, Action Unprepare),
 * 보관함 소비템 WBP_Town_ItemGrid(Source TownItems, Action Prepare, Filter Consumable). 이 자식들은 스스로 갱신한다.
 *
 * 동작 계약
 * - OnFacilitySet: UExpeditionDS::ExpeditionDungeons마다 DepartEntryClass 항목을 DepartList에 만들고 SetDungeon(한 번만).
 * - RefreshFacility: 항목마다 SetCanDepart(UExpeditionSubsys::CanDepart).
 *   LoadoutCountValue = 거점 인벤토리 배낭의 찬 칸 수, LoadoutCapacityValue = UTownSubsys::GetLoadoutCapacity.
 *   PendingNotice(있으면)는 정산 대기 중일 때만 보인다("지도를 먼저 정리하세요" 문구는 WBP).
 * - 출정 버튼은 항목 위젯(UTownDepartEntryWdgt)이 직접 StartNewExpedition을 부른다. 레벨이 바뀌면 화면은 함께 사라진다.
 */
UCLASS(Abstract)
class RA_API UTownDepartWdgt : public UTownFacilityWdgt
{
	GENERATED_BODY()

public:
	virtual void RefreshFacility() override;

protected:
	virtual void OnFacilitySet() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> DepartList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LoadoutCountValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LoadoutCapacityValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PendingNotice;

	/** 새 지도로 출정 항목 (WBP_Town_DepartEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownDepartEntryWdgt> DepartEntryClass;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownDepartEntryWdgt>> DepartEntries;
};
