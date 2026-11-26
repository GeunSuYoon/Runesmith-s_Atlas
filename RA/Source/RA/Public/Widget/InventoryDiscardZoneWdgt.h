#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryDiscardZoneWdgt.generated.h"

class UWidget;

/**
 * 배낭 칸을 끌어다 놓으면 버리는 구역 (M2-5, 2026-11-26 사용자 결정: 칸 밖, 지도 쪽에 놓으면 즉시 파기). 본문 T021.
 * WBP_Inventory_DiscardZone. WBP_Dungeon_Map의 지도 Overlay(MapGrid 위)에 칸을 덮도록 놓는다(Visible, 배경은 투명).
 * 지도 그림은 클릭을 쓰지 않으므로 이 구역이 위를 덮어도 된다.
 *
 * 동작 계약
 * - NativeOnDragEnter / NativeOnDragLeave: 끄는 것이 UInventorySlotDDO면 HighlightFrame(있으면) 보이기/숨기기.
 * - NativeOnDrop: UInventorySlotDDO면 소유 플레이어 폰의 UInventoryComp::DiscardSlot(Section, Index) → HighlightFrame 숨김 → true.
 *   아니면 false.
 * - NativeConstruct: HighlightFrame 숨김.
 * 표시 문구("여기에 놓으면 버립니다" 등)는 WBP의 HighlightFrame 안에 적는다.
 */
UCLASS(Abstract)
class RA_API UInventoryDiscardZoneWdgt : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** 끌고 있는 칸이 위에 있을 때만 보이는 표시(빨간 테두리·안내 문구) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HighlightFrame;
};
