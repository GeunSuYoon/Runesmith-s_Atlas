#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownQuestBoardWdgt.generated.h"

class UPanelWidget;
class UTownQuestEntryWdgt;
class UWidget;

/**
 * 출정 게시판의 의뢰 목록 (M3-1, WBP_Town_QuestBoard, 본문 T034). WBP_Town_Depart 안에 놓는 자식 위젯이고 스스로 갱신한다.
 *
 * 동작 계약
 * - NativeConstruct: UExpeditionSubsys::OnTownStateChanged 구독(NativeDestruct에서 해제) → Refresh.
 * - Refresh: UQuestSubsys::GetVisibleQuests 순서대로 QuestList에 EntryClass(UTownQuestEntryWdgt) 항목을 맞추고
 *   SetQuest(의뢰, UQuestSubsys::IsQuestCompleted(의뢰 ID)). 항목은 다시 쓰고 남는 것은 숨긴다.
 *   보일 의뢰가 없으면 EmptyNotice(있으면)를 보인다(문구는 WBP).
 * - 게임 인스턴스 서브시스템이 없으면(디자이너 미리보기) 아무것도 하지 않는다.
 */
UCLASS(Abstract)
class RA_API UTownQuestBoardWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> QuestList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyNotice;

	/** 의뢰 한 줄 (WBP_Town_QuestEntry). 배치한 인스턴스에도 지정한다 */
	UPROPERTY(EditAnywhere, Category = "Quest")
	TSubclassOf<UTownQuestEntryWdgt> EntryClass;

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTownQuestEntryWdgt>> Entries;
};
