#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "RuneChoiceWdgt.generated.h"

class UButton;
class UPanelWidget;
class URuneChoiceEntryWdgt;

/**
 * 임시 룬 3지선다 화면 (M2-1, WBP_Rune_Choice). ARAPC가 URuneChoiceSubsys::OnRuneChoiceRequested 때 만들어 띄운다.
 * 문구(제목, "건너뛰기")는 WBP 위젯 트리에 적고, C++는 후보 항목만 채운다.
 *
 * 동작 계약
 * - SetRequest(Request): ChoiceContainer의 자식을 Request.Choices 수에 맞춰 EntryWidgetClass 항목으로 만들거나 지우고(있는 항목은 다시 쓴다),
 *   항목마다 SetChoice(Index, 룬, 현재 중첩)를 부른다. 현재 중첩은 Request.Chooser의 URuneCombatComp::GetStackCount.
 *   SkipButton은 Request.bCanSkip일 때만 보인다.
 * - 항목 클릭 → 항목이 URuneChoiceSubsys::ConfirmRuneChoice(Index)를 부른다(항목 위젯이 직접 처리).
 * - SkipButton 클릭 → URuneChoiceSubsys::SkipRuneChoice.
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

	/** 건너뛰기 버튼 (선택) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SkipButton;

	/** 후보 항목 위젯 클래스 (WBP_Rune_ChoiceEntry) */
	UPROPERTY(EditDefaultsOnly, Category = "Rune Choice")
	TSubclassOf<URuneChoiceEntryWdgt> EntryWidgetClass;

private:
	UFUNCTION()
	void HandleSkipClicked();
};
