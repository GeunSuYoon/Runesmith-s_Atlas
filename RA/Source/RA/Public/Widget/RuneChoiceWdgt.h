#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "RuneChoiceWdgt.generated.h"

class UButton;
class UPanelWidget;
class UTextBlock;
class URuneChoiceEntryWdgt;
class URuneSocketSlotWdgt;
class UWidget;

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

	/**
	 * 후보 항목이 눌렸을 때 (M2-2, 본문 T024). URuneChoiceSubsys::ConfirmRuneChoice(Index)가 성공하면 끝(ARAPC가 위젯을 내린다).
	 * 실패하고 IsTempSocketFull이면 PendingChoiceIndex = Index로 교체 패널을 연다:
	 *   ReplacePanel 보이기, ReplaceSlotContainer에 ReplaceSlotClass 칸을 임시 룬 수만큼(다시 씀) SetSocket(i, Temporary, 룬)·SetClickable(true)로 채우고
	 *   OnSocketClicked → HandleReplaceSlotClicked. 영구 룬은 보여 주지 않는다(바꿀 수 없다).
	 * - HandleReplaceSlotClicked(i) → ConfirmRuneChoiceReplacing(PendingChoiceIndex, i).
	 * - ReplaceBackButton → 교체 패널을 닫고 후보 고르기로 돌아간다. ReplaceCancelButton → CancelRuneChoice(성소는 남는다).
	 * - SetRequest(리롤 포함)는 교체 패널을 닫는다. 패널은 NativeConstruct에서 Collapsed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	void SelectChoice(int32 ChoiceIndex);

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

	// ---- 소켓이 다 찼을 때 교체 (M2-2, 모두 선택) ----

	/** 교체 패널 전체 ("버릴 임시 룬을 고르세요" 문구는 WBP) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ReplacePanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> ReplaceSlotContainer;

	/** 다른 후보 고르기로 돌아가기 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ReplaceBackButton;

	/** 고르지 않고 닫기 (성소가 남는다) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ReplaceCancelButton;

	/** 교체 칸 위젯 (WBP_Rune_SocketSlot) */
	UPROPERTY(EditDefaultsOnly, Category = "Rune Choice")
	TSubclassOf<URuneSocketSlotWdgt> ReplaceSlotClass;

private:
	UFUNCTION()
	void HandleRerollClicked();

	UFUNCTION()
	void HandleReplaceSlotClicked(int32 SlotIndex);

	UFUNCTION()
	void HandleReplaceBackClicked();

	UFUNCTION()
	void HandleReplaceCancelClicked();

	void SetReplacePanelVisible(bool bVisible);

	int32 PendingChoiceIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URuneSocketSlotWdgt>> ReplaceSlotWidgets;
};
