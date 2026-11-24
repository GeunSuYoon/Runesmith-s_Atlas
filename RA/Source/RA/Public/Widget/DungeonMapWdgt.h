#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "Data/DungeonLayout.h"
#include "DungeonMapWdgt.generated.h"

class UDungeonSubsys;
class UTexture2D;

/**
 * Tab 지도 화면 (README 2장·6.1). UDungeonSubsys의 현재 층 지형과 그 층 기록을 매 프레임 직접 그린다(NativePaint).
 * 제목 줄에 층 이름·층 번호와 이 층/전체 층 기록 수를 보인다.
 * 열면 현재 층을 보고, 열어 둔 채 계단으로 층을 옮기면 옮겨 간 층으로 바뀐다(UDungeonSubsys::OnFloorChanged). 닫혀 있으면 아무것도 하지 않는다. 아래층 계단 칸(Exit)은 보라색 칸이다.
 * - 왼쪽: 방문한 칸, 방문 칸에서 이어진 통로(가 보지 않은 쪽은 짧은 출구 표시), 방문 칸에 붙은 금 간 벽,
 *         조사한 표식(기호·이름), 현재 칸 강조와 플레이어 위치 점. 북(+X)이 위, 동(+Y)이 오른쪽이다.
 * - 오른쪽: 탐사 배낭·안전 주머니 자리(M2-5). 지금은 빈 패널과 안내 문구만 그린다.
 * 위젯 트리가 없어도 동작한다. WBP_Dungeon_Map은 이 클래스를 부모로 두고 색·크기만 바꾼다.
 * 배낭 UI(M2-5)는 WBP에 위젯을 얹거나 이 클래스의 BackpackPanelWidth 영역에 배치한다.
 */
UCLASS()
class RA_API UDungeonMapWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UDungeonMapWdgt(const FObjectInitializer& ObjectInitializer);

	/**
	 * 보고 있는 층을 Delta만큼 옮긴다 (+1 = 아래층). 처음 열면 현재 층을 본다.
	 * ARAPC가 지도가 떠 있을 때 층 넘기기 입력(IA_MapFloor: 마우스 휠, ↑/↓)으로 부른다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void ShiftViewedFloor(int32 Delta);

	/** 지금 보고 있는 층 (0 = 1층) */
	UFUNCTION(BlueprintPure, Category = "Map")
	int32 GetViewedFloor() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// ---- 배치 ----

	/** 화면 가장자리 여백 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout")
	FMargin ScreenPadding = FMargin(48.f);

	/** 오른쪽 배낭 자리(M2-5) 너비 (px). 0이면 그리지 않는다. */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float BackpackPanelWidth = 320.f;

	/** 지도와 배낭 자리 사이 간격 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float PanelGap = 24.f;

	/** 제목 줄 높이 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float HeaderHeight = 56.f;

	/** 칸 사각형 크기 (칸 간격 대비 비율) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0.1", ClampMax = "1"))
	float CellFillRatio = 0.68f;

	/** 통로 굵기 (칸 간격 대비 비율) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0.01", ClampMax = "1"))
	float PassageWidthRatio = 0.22f;

	/** 금 간 벽 표시 길이 (칸 간격 대비 비율) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0.01", ClampMax = "1"))
	float CrackedWallLengthRatio = 0.4f;

	/** 현재 칸 강조 테두리 두께 (칸 간격 대비 비율) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0", ClampMax = "0.5"))
	float CurrentCellHaloRatio = 0.06f;

	/** 표식 기호 크기 (칸 간격 대비 비율) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0.05", ClampMax = "1"))
	float MarkIconRatio = 0.3f;

	/** 플레이어 위치 점 크기 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	float PlayerDotSize = 14.f;

	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	int32 TitleFontSize = 18;

	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	int32 LabelFontSize = 11;

	// ---- 색 ----

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor BackgroundColor = FLinearColor(0.f, 0.f, 0.f, 0.7f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor PanelColor = FLinearColor(0.08f, 0.07f, 0.06f, 0.9f);

	/** 칸 역할별 색. 없는 역할은 DefaultCellColor */
	UPROPERTY(EditAnywhere, Category = "Map|Color")
	TMap<EDungeonCellRole, FLinearColor> CellColors;

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor DefaultCellColor = FLinearColor(0.55f, 0.5f, 0.45f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor PassageColor = FLinearColor(0.75f, 0.7f, 0.6f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor CrackedWallColor = FLinearColor(0.9f, 0.4f, 0.1f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor CurrentCellColor = FLinearColor(1.f, 1.f, 1.f);

	/** 표식 기호 색 (MapIcon이 없을 때 사각 기호) */
	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor MarkColor = FLinearColor(0.95f, 0.8f, 0.25f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor PlayerColor = FLinearColor(0.9f, 0.15f, 0.15f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor TextColor = FLinearColor(0.95f, 0.92f, 0.85f);

	// ---- 문구 ----

	/** 배낭 자리 안내 문구 (M2-5에서 배낭 UI로 바뀐다) */
	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText BackpackPlaceholderText;

	/** 이번 출정에서 아직 가 보지 않은 층을 볼 때 문구 */
	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText UnvisitedFloorText;

	/** 층 넘기기 안내 (제목 아래 오른쪽) */
	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText FloorBrowseHintText;

	/** 지금 있는 층을 보고 있을 때 층 이름 뒤에 붙는 표시 */
	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText CurrentFloorMarkText;

	/** 던전이 없을 때 문구 */
	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText NoDungeonText;

private:
	/** 지도가 떠 있는 동안 층을 옮기면, 보고 있던 층과 상관없이 옮겨 간 층을 보여 준다. */
	UFUNCTION()
	void HandleFloorChanged(int32 FloorIndex);

	/** 표식 행의 MapIcon 브러시. 처음 그릴 때 불러 두고 다시 쓴다. 아이콘이 없으면 nullptr */
	const FSlateBrush* GetMarkIconBrush(const UDungeonSubsys& DungeonSubsys, FName MarkRowName) const;

	/** INDEX_NONE이면 현재 층을 따라간다 */
	int32 ViewedFloor = INDEX_NONE;

	/** 단색 사각형용 */
	FSlateBrush WhiteBrush;

	mutable TMap<FName, TSharedPtr<FSlateBrush>> MarkIconBrushes;

	UPROPERTY(Transient)
	mutable TArray<TObjectPtr<UTexture2D>> LoadedIcons;
};
