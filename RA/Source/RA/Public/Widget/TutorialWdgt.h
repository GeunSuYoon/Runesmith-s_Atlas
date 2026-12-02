#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TutorialWdgt.generated.h"

class UButton;
class UTextBlock;
class UWidget;

/**
 * 튜토리얼 안내 패널 (M3-2, 본문 T037, WBP_HUD_Tutorial). 거점 PC BP의 HUDWidgetClasses에 넣어 늘 만들어 두고,
 * 튜토리얼이 진행 중일 때만 보인다. 문구는 단계 데이터(UTutorialDefinitionDA)와 이 클래스의 형식 문자열, 라벨은 WBP.
 *
 * 동작 계약
 * - NativeConstruct: UTutorialSubsys의 OnTutorialChanged·OnTutorialFinished 구독, SkipButton 클릭 → SkipTutorial, Refresh.
 * - NativeDestruct: 구독 해제, 타이머 정리.
 * - Refresh: 진행 중이면 TutorialRoot 보이기, StepTitleText = 단계 Title, StepDescriptionText = Description,
 *   StepCounterText = StepCounterFormat({Index} = 단계 번호 + 1, {Count} = 단계 수),
 *   ProgressText = RequiredCount > 1일 때만 ProgressFormat({Current}, {Required}), 아니면 숨김. CompletedPanel 숨김.
 *   진행 중이 아니고 완료 표시 중이 아니면 TutorialRoot 숨김(Collapsed).
 * - HandleFinished(bSkipped): 건너뛰지 않았고 CompletedPanel이 있으면 TutorialRoot를 숨기고 CompletedPanel을 보이고
 *   CompletedText = 정의의 CompletedMessage, CompletedDisplayTime 뒤 숨김. 건너뛰었으면 바로 숨김.
 * - 모든 위젯 바인딩은 선택(BindWidgetOptional).
 */
UCLASS(Abstract)
class RA_API UTutorialWdgt : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void Refresh();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TutorialRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StepTitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StepDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StepCounterText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProgressText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SkipButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CompletedPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CompletedText;

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial")
	FText StepCounterFormat = NSLOCTEXT("RA", "TutorialStepCounter", "훈련 {Index}/{Count}");

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial")
	FText ProgressFormat = NSLOCTEXT("RA", "TutorialProgress", "({Current}/{Required})");

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial", meta = (ClampMin = "0"))
	float CompletedDisplayTime = 4.f;

private:
	UFUNCTION()
	void HandleTutorialChanged();

	UFUNCTION()
	void HandleTutorialFinished(bool bSkipped);

	UFUNCTION()
	void HandleSkipClicked();

	void HideCompleted();

	FTimerHandle CompletedTimer;
	bool bShowingCompleted = false;
};
