#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SystemMenuWdgt.generated.h"

class UButton;
class UCheckBox;
class USlider;
class UTextBlock;
class UWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSystemMenuCloseRequested, class USystemMenuWdgt*);

/**
 * Esc 시스템 메뉴 (M3-2, 사용자 결정 12-02, 본문 T037, WBP_System_Menu). 계속 · 조작 안내 · 설정 · 게임 종료.
 * 조작 안내(ControlsPanel)는 WBP에 미리 적은 고정 문구로 메뉴 옆에 늘 보인다(README 3장 키: WASD·좌클릭·Space·E·Tab·1/2/3·Esc).
 * 떠 있는 동안 게임은 멈춘다(ARAPC::bPauseWhileSystemMenu).
 *
 * 동작 계약
 * - NativeConstruct: 버튼 구독. ResumeButton → RequestClose. OptionsButton → OptionsPanel 보이기/숨기기 토글.
 *   QuitButton → QuitConfirmPanel 보이기(없으면 바로 종료). QuitConfirmButton → UKismetSystemLibrary::QuitGame(소유 PC, Quit, false).
 *   QuitCancelButton → QuitConfirmPanel 숨김. SkipTutorialButton → UTutorialSubsys::SkipTutorial 후 RequestClose.
 *   CameraShakeCheck: 체크 상태 = UGameOptionSubsys::IsCameraShakeEnabled, 바뀌면 SetCameraShakeEnabled.
 *   MouseSensitivitySlider (12-03, 3인칭): 범위 = UGameOptionSubsys::MouseSensitivityMin~Max, 값 = GetMouseSensitivityScale, 바뀌면 SetMouseSensitivityScale
 *   + MouseSensitivityValue = SensitivityFormat({Value}, 소수 첫째 자리).
 *   Refresh 호출.
 * - Refresh: OptionsPanel·QuitConfirmPanel 숨김(처음 열 때), ExpeditionQuitWarning = UExpeditionSubsys::IsExpeditionActive면 보임
 *   ("탐사 중 종료하면 출발 직전 상태로 돌아갑니다" 문구는 WBP), SkipTutorialButton = UTutorialSubsys 진행 중일 때만 보임,
 *   CameraShakeCheck 상태 갱신.
 * - NativeOnKeyDown 없음: Esc는 ARAPC가 IA_CloseUI로 받아 CloseSystemMenu를 부른다.
 * - RequestClose: OnCloseRequested(this).
 * - 모든 위젯 바인딩은 선택(BindWidgetOptional).
 */
UCLASS(Abstract)
class RA_API USystemMenuWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnSystemMenuCloseRequested OnCloseRequested;

	UFUNCTION(BlueprintCallable, Category = "System Menu")
	void RequestClose();

	UFUNCTION(BlueprintCallable, Category = "System Menu")
	void Refresh();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SkipTutorialButton;

	/** 조작 안내 (WBP 고정 문구, 늘 보임) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ControlsPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> OptionsPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCheckBox> CameraShakeCheck;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> MouseSensitivitySlider;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MouseSensitivityValue;

	/** {Value} = 감도 배율 */
	UPROPERTY(EditDefaultsOnly, Category = "System Menu")
	FText SensitivityFormat = NSLOCTEXT("SystemMenu", "SensitivityFormat", "x{Value}");

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuitConfirmPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitConfirmButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitCancelButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ExpeditionQuitWarning;

private:
	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleOptionsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleQuitConfirmClicked();

	UFUNCTION()
	void HandleQuitCancelClicked();

	UFUNCTION()
	void HandleSkipTutorialClicked();

	UFUNCTION()
	void HandleCameraShakeChanged(bool bIsChecked);

	UFUNCTION()
	void HandleMouseSensitivityChanged(float Value);

	void RefreshSensitivityText(float Value);
};
