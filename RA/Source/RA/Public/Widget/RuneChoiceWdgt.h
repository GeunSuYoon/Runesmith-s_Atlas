#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "RuneChoiceWdgt.generated.h"

class UButton;
class UPanelWidget;
class UTextBlock;
class URuneChoiceEntryWdgt;

/**
 * 임시 룬 3지선다 화면 (M2-1, WBP_Rune_Choice). ARAPC가 URuneChoiceSubsys::OnRuneChoiceRequested 때 만들어 띄운다.
 * 문구(제목, 버튼의 "새로고침 (", "/", ")")는 WBP 위젯 트리에 적고, C++는 후보 항목과 n·m 값만 채운다.
 * 건너뛰기는 없다(2026-11-26, 사용자 결정).
 *
 * 동작 계약
 * - SetRequest(Request): ChoiceContainer의 자식을 Request.Choices 수에 맞춰 EntryWidgetClass 항목으로 만들거나 지우고(있는 항목은 다시 쓴다),
 *   항목마다 SetChoice(Index, 룬, 현재 중첩)를 부른다. 현재 중첩은 Request.Chooser의 URuneCombatComp::GetStackCount.
 *   RerollCountValue = Request.RerollsRemaining, RerollMaxValue = Request.RerollsMax, RerollButton은 남은 횟수가 있을 때만 활성.
 * - 항목 클릭 → 항목이 URuneChoiceSubsys::ConfirmRuneChoice(Index)를 부른다(항목 위젯이 직접 처리).
 * - RerollButton 클릭 → URuneChoiceSubsys::RerollRuneChoice가 true면 GetPendingRequest로 SetRequest를 다시 부른다.
 * - 위젯을 내리는 일은 ARAPC가 OnRuneChoiceResolved에서 한다.
 */
UCLASS(abstract)
class RA_API URuneChoiceWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 후보를 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	void SetRequest(const FRuneChoiceRequest& Request);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 후보 항목을 담는 패널 (HorizontalBox 등) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ChoiceContainer;

	/** 전체 리롤 버튼 (선택) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RerollButton;

	/** 이번 출정에 남은 리롤 횟수 값 n (선택, "새로고침 (n/m)"의 괄호·글자는 WBP) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RerollCountValue;

	/** 이번 출정의 최대 리롤 횟수 값 m (선택) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RerollMaxValue;

	/** 후보 항목 위젯 클래스 (WBP_Rune_ChoiceEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Rune Choice")
	TSubclassOf<URuneChoiceEntryWdgt> EntryWidgetClass;

private:
	UFUNCTION()
	void HandleRerollClicked();
};
