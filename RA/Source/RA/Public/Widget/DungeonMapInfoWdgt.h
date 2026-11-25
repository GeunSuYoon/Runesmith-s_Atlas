#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DungeonMapInfoWdgt.generated.h"

class UDungeonSubsys;
class UTextBlock;

/**
 * Tab 지도 화면의 지도 정보 패널 (README 2장·6.1). UDungeonMapWdgt::MapInfo로 놓인다(UBackpackWdgt처럼 분리된 하위 위젯).
 * WBP_Dungeon_MapInfo가 이 클래스를 부모로 위젯 트리를 미리 만든다.
 * - 라벨("방문한 칸", "조사한 표식", "MapSeed", "지도 값어치", "G", "/", "층" 등 고정 문구)은 WBP에 미리 적은 TextBlock이다. C++는 건드리지 않는다.
 * - C++는 아래 값 TextBlock(*Value)에 숫자·이름만 넣는다. 모두 BindWidgetOptional이라 WBP에서 빼면 그 값은 건너뛴다.
 * - 보이기/숨기기만 하는 위젯(CurrentFloorMark·FloorStatsPanel)은 아무 위젯이나 된다(UWidget).
 *
 * 갱신은 Refresh 하나뿐이며, UDungeonMapWdgt가 자신의 갱신 이벤트(던전 생성·층 이동·칸 진입·표식 조사·벽 파괴·보는 층 변경)에서만 부른다.
 * 매 프레임 갱신하지 않는다.
 */
UCLASS(Abstract)
class RA_API UDungeonMapInfoWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * FloorIndex 층(0 = 1층)을 보는 기준으로 값을 다시 채운다.
	 * - 던전 없음: 값을 모두 비우고 패널 전체를 Collapsed. 있으면 HitTestInvisible
	 * - DungeonNameValue = UDungeonDefinitionDA::GetDisplayNameSafe
	 * - FloorNameValue = FDungeonFloorDef::DisplayName, 비면 FloorFallbackFormat {FloorNumber}
	 * - FloorNumberValue = FloorIndex + 1, NumFloorsValue = 전체 층 수
	 * - CurrentFloorMark: 보는 층이 지금 있는 층이면 보임, 아니면 Collapsed
	 * - MapSeedValue = 지도 기록의 MapSeed (자릿수 구분 없음)
	 * - 이 층 값(FloorCellsValue·FloorMarksValue·FloorMarkTotalValue): 그 층의 지형·기록이 있을 때만 채우고 FloorStatsPanel을 보인다.
	 *   안 가 본 층이면 비우고 FloorStatsPanel을 Collapsed.
	 * - 전체 값(TotalCellsValue·TotalMarksValue·OpenedWallsValue)과
	 *   지도 값어치(TotalGoldValue·CellGoldValue·MarkGoldValue·WallGoldValue)는 항상 채운다.
	 *   값어치 = UExpeditionSubsys::EvaluateMap(정의, 기록, 0). 의뢰 완료금은 귀환 때 정해지므로 0.
	 */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void Refresh(int32 FloorIndex);

protected:
	// ---- 값 TextBlock (WBP_Dungeon_MapInfo에서 같은 이름으로 만든다. 라벨은 따로 둔 TextBlock) ----

	/** 던전 이름 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DungeonNameValue;

	/** 보는 층의 이름 (예: "1층", "보스층") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorNameValue;

	/** 보는 층 번호 (1부터) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorNumberValue;

	/** 전체 층 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NumFloorsValue;

	/** "현재 층" 표시. 문구는 WBP에 적고 C++는 보이기/숨기기만 한다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CurrentFloorMark;

	/** MapSeed */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MapSeedValue;

	/** "이 층" 라벨과 값을 묶은 패널. 안 가 본 층이면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> FloorStatsPanel;

	/** 이 층 방문한 칸 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorCellsValue;

	/** 이 층 조사한 표식 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorMarksValue;

	/** 이 층 표식 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorMarkTotalValue;

	/** 전체 층 방문한 칸 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TotalCellsValue;

	/** 전체 층 조사한 표식 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TotalMarksValue;

	/** 지도 값어치 합계 (골드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TotalGoldValue;

	/** 방문 칸 몫 (골드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CellGoldValue;

	/** 조사 표식 몫 (골드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MarkGoldValue;

	/** 전체 층 부순 금 간 벽 수 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OpenedWallsValue;

	/** 부순 벽 몫 (골드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WallGoldValue;

	// ---- 값 문구 ----

	/** 층 이름(FDungeonFloorDef::DisplayName)이 비었을 때의 층 이름. 인자 {FloorNumber} */
	UPROPERTY(EditDefaultsOnly, Category = "Map|Text")
	FText FloorFallbackFormat = NSLOCTEXT("DungeonMapInfo", "FloorFallback", "{FloorNumber}층");

private:
	UDungeonSubsys* GetDungeonSubsys() const;

	/** Block이 있으면 Text를 넣는다 */
	static void SetValue(UTextBlock* Block, const FText& Text);

	/** Target이 있으면 보이기(HitTestInvisible)/숨기기(Collapsed) */
	static void SetShown(UWidget* Target, bool bShown);
};
