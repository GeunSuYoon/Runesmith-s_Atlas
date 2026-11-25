#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/DungeonLayout.h"
#include "DungeonMapWdgt.generated.h"

class UBackpackWdgt;
class UDungeonMapGridWdgt;
class UDungeonSubsys;
class UTextBlock;

/**
 * Tab 지도 화면 (README 2장·6.1). WBP_Dungeon_Map이 이 클래스를 부모로 위젯 트리를 미리 만들어 둔다.
 * - 지형: MapGrid(UDungeonMapGridWdgt)가 NativePaint로 매 프레임 그린다.
 * - 바깥 정보: 제목·요약·지도 값어치·층 넘기기 안내·알림 문구는 UMG 텍스트(BindWidget)이고,
 *   값이 바뀔 때만 RefreshInfo로 고친다. 매 프레임 갱신하지 않는다.
 * - 오른쪽: 탐사 배낭(Backpack, UBackpackWdgt). 내용은 M2-5.
 *
 * 갱신 시점 (떠 있는 동안만 구독, NativeConstruct에서 구독하고 NativeDestruct에서 해제)
 * - NativeConstruct: ViewedFloor = INDEX_NONE(현재 층) → MapGrid->SetViewedFloor → RefreshInfo
 * - UDungeonSubsys::OnDungeonBuilt·OnFloorChanged: 현재 층을 따라가게 되돌리고 RefreshInfo
 * - UDungeonSubsys::OnCellEntered·OnMarkSurveyed·OnEdgeChanged: RefreshInfo
 * - ShiftViewedFloor(ARAPC의 IA_MapFloor): 볼 층을 바꾸고 MapGrid->SetViewedFloor → RefreshInfo
 *
 * 클릭을 막지 않는다(NativeConstruct에서 HitTestInvisible). 문구는 이 클래스 기본값(WBP)에서, 글꼴·배치는 WBP 위젯 트리에서 바꾼다.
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
	 * 바깥 정보를 지금 상태로 다시 채운다. 위의 이벤트에서만 부른다.
	 * - 던전 없음: NoticeText = NoDungeonText(보임), 제목·요약·값어치·안내는 빈 문구
	 * - TitleText = TitleFormat {Dungeon} {Floor} {FloorNumber} {NumFloors} {CurrentMark} {MapSeed}
	 *   ({Floor}는 FDungeonFloorDef::DisplayName, 비면 FloorFallbackFormat {FloorNumber}. {CurrentMark}는 지금 있는 층이면 CurrentFloorMarkText)
	 * - FloorHintText: 층이 2개 이상이면 FloorBrowseHintText(보임), 아니면 Collapsed
	 * - 보는 층의 지형·기록이 없으면(안 가 본 층) NoticeText = UnvisitedFloorText(보임), 요약은 빈 문구. 있으면 NoticeText Collapsed
	 * - SummaryText = SummaryFormat {FloorCells} {FloorMarks} {FloorMarkTotal} {TotalCells} {TotalMarks}
	 * - ValueText = ValueFormat {Total} {CellGold} {MarkGold} (UExpeditionSubsys::EvaluateMap(정의, 기록, 0). 의뢰 완료금은 귀환 때 정해지므로 0)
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

	/** 던전 이름·층·MapSeed */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** 이 층/전체 방문 칸·조사 표식 수 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SummaryText;

	/** 지도 값어치 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;

	/** 층 넘기기 안내. 층이 하나면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorHintText;

	/** 지형 자리 가운데의 알림(던전 없음·안 가 본 층). 평소에는 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NoticeText;

	/** 탐사 배낭 (WBP_Backpack). 스스로 갱신한다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBackpackWdgt> Backpack;

	// ---- 문구 (FText::Format 인자 이름은 RefreshInfo 주석대로) ----

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText TitleFormat = NSLOCTEXT("DungeonMap", "Title", "{Dungeon}  {Floor} ({FloorNumber}/{NumFloors}) {CurrentMark}   MapSeed {MapSeed}");

	/** 층 이름이 없을 때 {FloorNumber} */
	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText FloorFallbackFormat = NSLOCTEXT("DungeonMap", "FloorFallback", "{FloorNumber}층");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText CurrentFloorMarkText = NSLOCTEXT("DungeonMap", "CurrentFloorMark", "· 현재 층");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText SummaryFormat = NSLOCTEXT("DungeonMap", "Summary", "이 층: 방문한 칸 {FloorCells}  조사한 표식 {FloorMarks} / {FloorMarkTotal}     전체: 방문한 칸 {TotalCells}  조사한 표식 {TotalMarks}");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText ValueFormat = NSLOCTEXT("DungeonMap", "Value", "지도 값어치 {Total}G (칸 {CellGold} + 표식 {MarkGold})");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText FloorBrowseHintText = NSLOCTEXT("DungeonMap", "FloorBrowseHint", "↑ / ↓ · 마우스 휠: 층 넘겨 보기");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText UnvisitedFloorText = NSLOCTEXT("DungeonMap", "UnvisitedFloor", "아직 내려가 보지 않은 층이다.");

	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText NoDungeonText = NSLOCTEXT("DungeonMap", "NoDungeon", "이곳에는 기록할 지도가 없다.");

private:
	UDungeonSubsys* GetDungeonSubsys() const;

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

	/** INDEX_NONE이면 현재 층을 따라간다 */
	int32 ViewedFloor = INDEX_NONE;
};
