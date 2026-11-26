#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/DungeonLayout.h"
#include "DungeonMapWdgt.generated.h"

class UBackpackWdgt;
class UDungeonMapGridWdgt;
class UDungeonMapInfoWdgt;
class UDungeonSubsys;

/**
 * Tab 지도 화면 (README 2장·6.1). WBP_Dungeon_Map이 이 클래스를 부모로 위젯 트리를 미리 만들어 둔다.
 * - 지형: MapGrid(UDungeonMapGridWdgt)가 NativePaint로 매 프레임 그린다.
 * - 지도 정보: MapInfo(UDungeonMapInfoWdgt) 패널. 라벨은 WBP에 미리 적혀 있고 값만 MapInfo->Refresh가 바꾼다.
 * - 층 넘기기 안내·알림: 문구는 WBP에 미리 적은 위젯이고, C++는 보이기/숨기기만 한다.
 * - 오른쪽: 탐사 배낭(Backpack, UBackpackWdgt). 내용은 M2-5.
 *
 * 갱신 시점 (떠 있는 동안만 구독, NativeConstruct에서 구독하고 NativeDestruct에서 해제). 매 프레임 갱신하지 않는다.
 * - NativeConstruct: ViewedFloor = INDEX_NONE(현재 층) → MapGrid->SetViewedFloor → RefreshInfo
 * - UDungeonSubsys::OnDungeonBuilt·OnFloorChanged: 현재 층을 따라가게 되돌리고 RefreshInfo
 * - UDungeonSubsys::OnCellEntered·OnMarkSurveyed·OnEdgeChanged: RefreshInfo
 * - ShiftViewedFloor(ARAPC의 IA_MapFloor): 볼 층을 바꾸고 MapGrid->SetViewedFloor → RefreshInfo
 *
 * 자신은 클릭을 막지 않고 자식(배낭 칸·버튼)만 클릭을 받는다(NativeConstruct에서 SelfHitTestInvisible, M2-5). OnCellsRevealed(조명탄)에도 RefreshInfo. 문구·글꼴·배치는 모두 WBP 위젯 트리에서 바꾼다.
 */
UCLASS(Abstract)
class RA_API UDungeonMapWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * 보고 있는 층을 Delta만큼 옮긴다 (+1 = 아래층, 0층~마지막 층으로 자른다). 처음 열면 현재 층을 본다.
	 * ARAPC가 지도가 떠 있을 때 층 넘기기 입력(IA_MapFloor: 마우스 휠, ↑/↓)으로 부른다.
	 * MapGrid->SetViewedFloor와 RefreshInfo를 부른다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void ShiftViewedFloor(int32 Delta);

	/** 지금 보고 있는 층 (0 = 1층). 던전이 없으면 0 */
	UFUNCTION(BlueprintPure, Category = "Map")
	int32 GetViewedFloor() const;

	/**
	 * 바깥 정보를 지금 상태로 맞춘다. 위의 이벤트에서만 부른다.
	 * - MapInfo->Refresh(GetViewedFloor()) (던전이 없으면 MapInfo가 스스로 숨는다)
	 * - FloorHintText: 던전이 있고 층이 2개 이상이면 보임, 아니면 Collapsed
	 * - NoDungeonNotice: 던전이 없으면 보임
	 * - UnvisitedFloorNotice: 던전이 있고 보는 층의 지형·기록이 없으면(안 가 본 층) 보임
	 * 선택 위젯(BindWidgetOptional)이 없으면 그 항목은 건너뛴다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void RefreshInfo();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ---- 위젯 트리 (WBP_Dungeon_Map에서 같은 이름으로 만든다) ----

	/** 지형 그림 (WBP_Dungeon_MapGrid) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDungeonMapGridWdgt> MapGrid;

	/** 지도 정보 패널 (WBP_Dungeon_MapInfo). 라벨은 WBP, 값은 MapInfo->Refresh */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDungeonMapInfoWdgt> MapInfo;

	/** 층 넘기기 안내 (문구는 WBP). 층이 하나면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> FloorHintText;

	/** 지형 자리 가운데의 "기록할 지도가 없다" 알림 (문구는 WBP). 던전이 없을 때만 보인다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NoDungeonNotice;

	/** 지형 자리 가운데의 "아직 내려가 보지 않은 층" 알림 (문구는 WBP). 안 가 본 층을 볼 때만 보인다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> UnvisitedFloorNotice;

	/** 탐사 배낭 (WBP_Backpack). 스스로 갱신한다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBackpackWdgt> Backpack;

private:
	UDungeonSubsys* GetDungeonSubsys() const;

	/** Target이 있으면 보이기(HitTestInvisible)/숨기기(Collapsed) */
	static void SetShown(UWidget* Target, bool bShown);

	/** 볼 층을 바꾸고 MapGrid에 넘긴다 (INDEX_NONE = 현재 층) */
	void SetViewedFloorInternal(int32 FloorIndex);

	// UDungeonSubsys 이벤트
	UFUNCTION()
	void HandleDungeonBuilt();

	/** 지도가 떠 있는 동안 층을 옮기면, 보고 있던 층과 상관없이 옮겨 간 층을 보여 준다. */
	UFUNCTION()
	void HandleFloorChanged(int32 FloorIndex);

	UFUNCTION()
	void HandleCellEntered(FIntPoint Coord, bool bFirstVisit);

	UFUNCTION()
	void HandleEdgeChanged(FIntPoint Coord, EDungeonDir Dir, EDungeonEdge NewEdge);

	UFUNCTION()
	void HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName);

	/** 탐지 조명탄으로 칸을 드러냈을 때 (M2-5) */
	UFUNCTION()
	void HandleCellsRevealed();

	/** INDEX_NONE이면 현재 층을 따라간다 */
	int32 ViewedFloor = INDEX_NONE;
};
