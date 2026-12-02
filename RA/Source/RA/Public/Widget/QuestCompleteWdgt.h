#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuestCompleteWdgt.generated.h"

class UButton;
class UQuestDefinitionDA;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnQuestCompleteCloseRequested, class UQuestCompleteWdgt*);

/**
 * 의뢰 완료 화면 (M3-1, WBP_Town_QuestComplete, 본문 T034, 2026-12-02 사용자 결정: 결과창 뒤 완료 화면).
 * 거점 결과창을 닫았을 때 이번 귀환으로 완료한 의뢰 중 CompletionTitle이 있는 것이 있으면 ARAPC가 한 번 띄운다(MVP 완료).
 *
 * 동작 계약
 * - ShowQuest(의뢰): TitleText = CompletionTitle, MessageText = CompletionMessage, QuestNameText = 의뢰 GetDisplayNameSafe → OnQuestShown(BP).
 * - NativeConstruct: CloseButton → RequestClose.
 * - RequestClose: OnCloseRequested(this) — ARAPC가 받아 내린다.
 */
UCLASS(Abstract)
class RA_API UQuestCompleteWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void ShowQuest(UQuestDefinitionDA* Quest);

	UFUNCTION(BlueprintCallable, Category = "Quest")
	void RequestClose();

	FOnQuestCompleteCloseRequested OnCloseRequested;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest")
	void OnQuestShown();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

private:
	UFUNCTION()
	void HandleCloseClicked();
};
