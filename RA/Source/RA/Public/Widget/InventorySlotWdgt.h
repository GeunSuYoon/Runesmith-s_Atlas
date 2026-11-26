#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/InventoryData.h"
#include "InventorySlotWdgt.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UWidget;
class UInventorySlotWdgt;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventorySlotClicked, UInventorySlotWdgt*);

/**
 * 배낭·안전 주머니 칸 하나 (M2-5, WBP_Inventory_Slot). 본문 T021.
 * 부모 위젯(UBackpackWdgt, UInventoryReplaceWdgt)이 만들어 SetSlot으로 채우고 클릭 델리게이트를 듣는다.
 *
 * 동작 계약
 * - NativeConstruct: SlotButton OnClicked → OnSlotClicked.Broadcast(this).
 * - NativeOnMouseButtonDown: 오른쪽 버튼이면 OnSlotRightClicked.Broadcast(this) 후 Handled(README 6.1 우클릭 파기). 그 밖은 Super.
 * - SetSlot(Section, Index, Stack): 값을 기억한다. 빈 칸이면 Icon 숨김·CountText 숨김·NameText 비움.
 *   아니면 UItemDefinitionDA::Resolve(Stack.ItemId)의 Icon(없으면 숨김)·DisplayName(NameText)·개수(2 이상일 때만 CountText).
 * - SetSelected(b): SelectedFrame(있으면) 보이기/숨기기.
 * 문구·글꼴·배치는 WBP. 매 프레임 갱신하지 않는다.
 */
UCLASS(Abstract)
class RA_API UInventorySlotWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSlot(EInventorySection InSection, int32 InIndex, const FItemStack& InStack);
	void SetSelected(bool bSelected);

	EInventorySection GetSection() const { return Section; }
	int32 GetIndex() const { return Index; }
	const FItemStack& GetStack() const { return Stack; }

	FOnInventorySlotClicked OnSlotClicked;
	FOnInventorySlotClicked OnSlotRightClicked;

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SlotButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** 선택 표시(테두리 등) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedFrame;

private:
	UFUNCTION()
	void HandleSlotButtonClicked();

	EInventorySection Section = EInventorySection::Backpack;
	int32 Index = INDEX_NONE;
	FItemStack Stack;
};
