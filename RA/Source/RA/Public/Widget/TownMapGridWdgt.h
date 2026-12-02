#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "TownMapGridWdgt.generated.h"

/**
 * 거점 간이 지도 (M3-2, 사용자 요청 12-02: 거점에서 Tab → 어디에 무엇이 있고 플레이어가 어디 있는지만).
 * WBP_Town_Map 안에 놓는다. 던전 지도(UDungeonMapGridWdgt)처럼 NativePaint로 매 프레임 그린다.
 *
 * 그리는 것 (레벨 이름·좌표를 코드에 두지 않는다. 월드의 액터를 찾는다)
 * - 거점 시설(ATownFacilityAct): 사각형 + GetFacilityName 이름표.
 * - 훈련장(ATrainingZoneVol): 구역 사각형 + TrainingZoneLabel.
 * - 플레이어 폰: 점 + 바라보는 방향 선.
 * 범위 = 위 모든 점·구역을 감싸는 상자 + WorldMargin, 가로세로 비율을 유지해 위젯 크기에 맞춘다. 북(+X) = 화면 위, 동(+Y) = 화면 오른쪽(던전 지도와 같다).
 * 색·크기·문구는 WBP 기본값에서 바꾼다.
 */
UCLASS()
class RA_API UTownMapGridWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UTownMapGridWdgt(const FObjectInitializer& ObjectInitializer);

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** 표시 범위 바깥 여백 (월드 cm) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float WorldMargin = 600.f;

	/** 위젯 가장자리 여백 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float ScreenPadding = 16.f;

	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	float FacilityMarkerSize = 18.f;

	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	float PlayerMarkerSize = 12.f;

	/** 플레이어 방향 선 길이 (px) */
	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "0"))
	float PlayerFacingLength = 18.f;

	UPROPERTY(EditAnywhere, Category = "Map|Layout", meta = (ClampMin = "1"))
	int32 LabelFontSize = 13;

	UPROPERTY(EditAnywhere, Category = "Map|Text")
	FText TrainingZoneLabel = NSLOCTEXT("RA", "TownMapTrainingZone", "훈련장");

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor BackgroundColor = FLinearColor(0.08f, 0.08f, 0.09f, 0.9f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor ZoneColor = FLinearColor(0.3f, 0.45f, 0.75f, 0.35f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor FacilityColor = FLinearColor(0.85f, 0.65f, 0.3f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor PlayerColor = FLinearColor(0.3f, 0.95f, 0.45f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Map|Color")
	FLinearColor LabelColor = FLinearColor(0.92f, 0.92f, 0.92f, 1.f);

private:
	FSlateBrush WhiteBrush;
};
