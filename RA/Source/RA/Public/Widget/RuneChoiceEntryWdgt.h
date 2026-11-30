#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RuneChoiceEntryWdgt.generated.h"

class UButton;
class UImage;
class UTextBlock;
class URuneDefinitionDA;
class URuneChoiceWdgt;

/**
 * 3지선다 후보 하나 (M2-1, WBP_Rune_ChoiceEntry).
 * 라벨 문구는 WBP에 적고 C++는 값만 채운다.
 *
 * 동작 계약
 * - SetChoice(Index, Rune, CurrentStack): 고르면 될 중첩 = min(CurrentStack + 1, Rune->MaxStack).
 *   NameText = Rune->DisplayName, StackText = StackFormat({Current}, {Next}, {Max}),
 *   DescriptionText = 고르면 될 중첩 단계의 Description(GetStackLevel), Icon = Rune->Icon(동기 로드, 없으면 숨김).
 * - SelectButton 클릭 → 부모 URuneChoiceWdgt::SelectChoice(ChoiceIndex)(SetChoiceOwner로 받은 것, 없으면 URuneChoiceSubsys::ConfirmRuneChoice).
 *   한 번 누르면 비활성화해 중복 선택을 막되, 소켓 교체 패널에서 돌아오면(SetChoice가 다시 불리거나 SetSelectable(true)) 다시 켠다(M2-2, T024).
 */
UCLASS(abstract)
class RA_API URuneChoiceEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	void SetChoice(int32 InChoiceIndex, URuneDefinitionDA* Rune, int32 CurrentStack);

	/** 고른 결과를 넘길 3지선다 화면 (M2-2) */
	void SetChoiceOwner(URuneChoiceWdgt* InOwner);

	/** 선택 버튼 활성 (교체 패널에서 돌아올 때 다시 켠다, M2-2) */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	void SetSelectable(bool bSelectable);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 이 후보 고르기 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SelectButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** 중첩 변화 (예: "1 → 2 / 3") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StackText;

	/** 고르면 될 중첩의 설명 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;

	/** StackText 형식. 인자 {Current}, {Next}, {Max} */
	UPROPERTY(EditDefaultsOnly, Category = "Rune Choice")
	FText StackFormat = NSLOCTEXT("RuneChoice", "StackFormat", "{Current} → {Next} / {Max}");

private:
	UFUNCTION()
	void HandleSelectClicked();

	int32 ChoiceIndex = INDEX_NONE;
	TWeakObjectPtr<URuneChoiceWdgt> OwnerChoice;
};
