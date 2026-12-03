#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "RadarWdgt.generated.h"

/**
 * 좌측 상단 레이더 (2026-12-03 사용자 요청·결정, 3인칭 전환과 함께, WBP_HUD_RadarView).
 * 플레이어가 보는 방향과 주변 적의 위치를 보여 준다. 카메라 정면이 늘 위쪽이다(카메라와 함께 돈다).
 * WBP_HUD_Radar(HUD 위젯, 왼쪽 위 크기 상자) 안에 놓고 크기는 그 상자가 정한다. 던전 지도(UDungeonMapGridWdgt)처럼 NativePaint로 매 프레임 그린다.
 *
 * 동작 계약
 * - 중심 = 소유 폰 위치, 위쪽 = 소유 PC의 컨트롤러(카메라) Yaw, 반지름 = RadarRange(cm).
 * - 배경 원(BackgroundColor) → 거리 링 RingCount개(RingColor) → 시야 부채꼴 선(ViewConeHalfAngle, 0이면 없음)
 *   → 대상 점 → 플레이어 화살표(가운데, 캐릭터가 향한 방향을 카메라 기준으로 돌린 삼각형).
 * - 대상 = 월드의 ACombatChar 중 소유 폰이 아니고 ASC에 TrackedTags 중 하나가 있고 IgnoredTags가 하나도 없는 것(기본 Team.Enemy, State.Dead 제외).
 *   AEnemyChar::IsBoss면 BossColor·BossDotSize. 범위 밖 대상은 bShowOutOfRangeAtEdge면 가장자리에 OutOfRangeOpacity로, 아니면 그리지 않는다.
 * - 표식 (2026-12-03): bShowMarks면 조사하지 않은 ADungeonMarkAct 중 소유 폰 ASC의 UStatAttrSet::MarkDetectRadius 안에 있는 것을
 *   MarkColor 마름모(MarkSize)로 그린다(범위 밖이면 가장자리). 반경이 0이면 그리지 않는다.
 * - 마우스를 받지 않는다. 폰이 없으면 배경만 그린다.
 */
UCLASS()
class RA_API URadarWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	URadarWdgt(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** 레이더 반지름이 나타내는 월드 거리 (cm) */
	UPROPERTY(EditAnywhere, Category = "Radar", meta = (ClampMin = "100"))
	float RadarRange = 2500.f;

	/** 이 태그 중 하나를 가진 대상을 보인다 */
	UPROPERTY(EditAnywhere, Category = "Radar")
	FGameplayTagContainer TrackedTags;

	/** 이 태그 중 하나라도 있으면 보이지 않는다 */
	UPROPERTY(EditAnywhere, Category = "Radar")
	FGameplayTagContainer IgnoredTags;

	/** 범위 밖 대상을 가장자리에 흐리게 보인다 */
	UPROPERTY(EditAnywhere, Category = "Radar")
	bool bShowOutOfRangeAtEdge = true;

	UPROPERTY(EditAnywhere, Category = "Radar", meta = (ClampMin = "0", ClampMax = "1"))
	float OutOfRangeOpacity = 0.45f;

	/** 안쪽 거리 링 수 (바깥 테두리 제외) */
	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "0"))
	int32 RingCount = 1;

	/** 카메라 시야를 나타내는 두 선의 반각 (도). 0이면 그리지 않는다 */
	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "0", ClampMax = "90"))
	float ViewConeHalfAngle = 40.f;

	/** 위젯 가장자리 여백 (px) */
	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "0"))
	float ScreenPadding = 4.f;

	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "1"))
	float EnemyDotSize = 8.f;

	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "1"))
	float BossDotSize = 13.f;

	/** 플레이어 화살표 길이 (px) */
	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "1"))
	float PlayerArrowSize = 14.f;

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor BackgroundColor = FLinearColor(0.03f, 0.04f, 0.05f, 0.7f);

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor RingColor = FLinearColor(0.7f, 0.75f, 0.8f, 0.35f);

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor ViewConeColor = FLinearColor(0.9f, 0.85f, 0.5f, 0.45f);

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor PlayerColor = FLinearColor(0.3f, 0.95f, 0.45f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor EnemyColor = FLinearColor(0.95f, 0.25f, 0.2f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor BossColor = FLinearColor(1.f, 0.55f, 0.1f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Radar")
	bool bShowMarks = true;

	UPROPERTY(EditAnywhere, Category = "Radar|Layout", meta = (ClampMin = "1"))
	float MarkSize = 12.f;

	UPROPERTY(EditAnywhere, Category = "Radar|Color")
	FLinearColor MarkColor = FLinearColor(0.35f, 0.8f, 1.f, 1.f);

private:
	FSlateBrush CircleBrush;
};
