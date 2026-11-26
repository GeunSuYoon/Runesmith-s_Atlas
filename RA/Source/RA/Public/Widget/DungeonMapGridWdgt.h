#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "Data/DungeonLayout.h"
#include "DungeonMapGridWdgt.generated.h"

class UDungeonSubsys;
class UTexture2D;

/**
 * Tab 지도의 지형 그림 (README 2장). UDungeonMapWdgt의 위젯 트리 안에 MapGrid라는 이름으로 놓인다.
 * 지형만 NativePaint로 매 프레임 그린다. 제목·요약·값어치·안내 문구는 그리지 않는다(UDungeonMapWdgt의 UMG 텍스트가 맡는다).
 *
 * 그리는 것 (ViewedFloor 층의 UDungeonSubsys::FindFloorLayout·FindFloorRecord 기준)
 * - 방문한 칸(역할별 색), 방문 칸에서 이어진 통로(가 보지 않은 쪽은 짧은 출구), 방문 칸에 붙은 금 간 벽
 * - 조사한 표식의 기호(FDungeonMarkRow::MapIcon, 없으면 사각 기호)와 이름
 * - 지금 있는 층을 볼 때만: 현재 칸 강조 테두리, 플레이어 위치 점
 * - 북(+X)이 위, 동(+Y)이 오른쪽. 격자는 이 위젯 크기(GridPadding 뺀 영역)에 맞춰 가운데 둔다.
 * 던전이 없거나 그 층 기록·지형이 없으면 아무것도 그리지 않는다(안내 문구는 UDungeonMapWdgt::NoDungeonNotice·UnvisitedFloorNotice).
 *
 * 위젯은 상태를 갖지 않는다(볼 층과 표식 아이콘 브러시 캐시만). 색·크기는 WBP_Dungeon_MapGrid 클래스 기본값에서 바꾼다.
 */
UCLASS()
class RA_API UDungeonMapGridWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UDungeonMapGridWdgt(const FObjectInitializer& ObjectInitializer);

	/** 그릴 층 (0 = 1층). INDEX_NONE이면 UDungeonSubsys::GetCurrentFloor를 따라간다. UDungeonMapWdgt가 보는 층이 바뀔 때 부른다. */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void SetViewedFloor(int32 FloorIndex);

protected:
	/** 위 설명대로 지형을 그린다. 기존 UDungeonMapWdgt::NativePaint(f990fa9)의 격자 부분을 옮긴다. */
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// ---- 배치 ----

	/** 위젯 가장자리에서 격자까지 여백 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout")
	FMargin GridPadding = FMargin(8.f);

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

	/** 표식 이름 글자 크기 */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	int32 LabelFontSize = 11;

	// ---- 색 ----

	/** 칸 역할별 색. 없는 역할은 DefaultCellColor */
	UPROPERTY(EditAnywhere, Category = "Map|Color")
	TMap<EDungeonCellRole, FLinearColor> CellColors;

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor DefaultCellColor = FLinearColor(0.55f, 0.5f, 0.45f);

	UPROPERTY(EditDefaultsOnly, Category = "Map|Color", meta = (ClampMin = "0", ClampMax = "1"))
	float RevealedCellOpacity = 0.4f;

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

	/** 표식 이름 색 */
	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor LabelColor = FLinearColor(0.95f, 0.92f, 0.85f);

private:
	/** ViewedFloor를 실제 층 번호로 바꾼다. 던전이 없으면 0 */
	int32 ResolveViewedFloor(const UDungeonSubsys& DungeonSubsys) const;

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
