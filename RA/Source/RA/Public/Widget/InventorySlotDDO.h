#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Data/InventoryData.h"
#include "InventorySlotDDO.generated.h"

/**
 * 배낭 칸 끌기 (M2-5, 2026-11-26 사용자 결정: 버리기는 드래그 앤 드롭). UInventorySlotWdgt::NativeOnDragDetected가 만든다.
 * 놓는 곳: 다른 칸(UInventorySlotWdgt::NativeOnDrop → MoveSlot), 버리기 구역(UInventoryDiscardZoneWdgt::NativeOnDrop → DiscardSlot).
 * 그 밖에 놓으면 아무 일도 없다(취소).
 */
UCLASS()
class RA_API UInventorySlotDDO : public UDragDropOperation
{
	GENERATED_BODY()

public:
	/** 끌기 시작한 칸 */
	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	EInventorySection Section = EInventorySection::Backpack;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Index = INDEX_NONE;

	/** 거점 창고 칸에서 끈 것(M3-4, UTownStorageSlotsWdgt). 그러면 Section·Index 대신 ItemId·Count를 본다 */
	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	bool bFromStorage = false;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	FPrimaryAssetId ItemId;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Count = 0;
};
