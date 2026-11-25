#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BackpackWdgt.generated.h"

class UPanelWidget;
class UTextBlock;

/**
 * 탐사 배낭 (README 6.1: 배낭 칸 + 안전 주머니). Tab 지도 화면 오른쪽에 놓인다(UDungeonMapWdgt::Backpack).
 * WBP_Backpack이 이 클래스를 부모로 컨테이너를 미리 만들어 두고, 칸 위젯(SlotWidgetClass)은 RefreshBackpack이 개수만큼 채운다.
 *
 * 지금(M1): 칸 내용이 없다. 빈 칸 위젯만 BackpackSlotCount·SafePouchSlotCount 개 만든다.
 * M2-5: 배낭 내용(인벤토리)을 읽어 칸마다 채우고, 인벤토리 변경 델리게이트에서 RefreshBackpack을 부른다.
 *       칸 위젯 C++ 클래스(칸 하나 = 아이템 하나)와 채우는 함수는 그때 이 클래스에 더한다.
 * 매 프레임 갱신하지 않는다. 칸 위젯은 다시 쓰고, 개수가 달라질 때만 만들거나 지운다.
 */
UCLASS(Abstract)
class RA_API UBackpackWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * 칸 위젯을 지금 상태로 맞춘다.
	 * SlotContainer에 BackpackSlotCount개, SafePouchContainer(있으면)에 SafePouchSlotCount개를 SyncSlotWidgets로 맞춘다.
	 * SlotWidgetClass가 비어 있으면 칸을 만들지 않는다. PlaceholderText(있으면)는 M2-5 전까지 보인다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void RefreshBackpack();

protected:
	/** RefreshBackpack을 한 번 부른다. */
	virtual void NativeConstruct() override;

	// ---- 위젯 트리 (WBP_Backpack에서 같은 이름으로 만든다) ----

	/** 배낭 칸을 담는 패널 (UniformGridPanel·WrapBox 등 아무 패널) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotContainer;

	/** 안전 주머니 칸을 담는 패널 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SafePouchContainer;

	/** M2-5 전 안내 문구 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlaceholderText;

	// ---- 설정 ----

	/** 칸 하나의 위젯 (WBP_Backpack_Slot). 비우면 칸을 만들지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Backpack")
	TSubclassOf<UUserWidget> SlotWidgetClass;

	/** 배낭 칸 수 (README 6.1). M2-5에서 배낭 데이터가 생기면 그 값을 따른다 */
	UPROPERTY(EditDefaultsOnly, Category = "Backpack", meta = (ClampMin = "0"))
	int32 BackpackSlotCount = 6;

	/** 안전 주머니 칸 수 (README 6.1) */
	UPROPERTY(EditDefaultsOnly, Category = "Backpack", meta = (ClampMin = "0"))
	int32 SafePouchSlotCount = 1;

private:
	/**
	 * Container의 칸 위젯 수를 Count에 맞춘다. 모자라면 SlotWidgetClass로 만들어 Container와 InOutSlots에 더하고,
	 * 남으면 뒤에서부터 Container에서 빼고 InOutSlots에서 지운다. Container가 없으면 아무것도 하지 않는다.
	 */
	void SyncSlotWidgets(UPanelWidget* Container, int32 Count, TArray<TObjectPtr<UUserWidget>>& InOutSlots);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> BackpackSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> SafePouchSlots;
};
