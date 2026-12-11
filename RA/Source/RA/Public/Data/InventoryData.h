#pragma once

#include "CoreMinimal.h"
#include "UObject/PrimaryAssetId.h"
#include "InventoryData.generated.h"

/**
 * 아이템 한 묶음 (M2-5). 배낭 칸 하나·드롭 하나·출정 준비물 한 줄에 쓴다.
 * 저장(URASG, M2-6)에 그대로 들어가므로 에셋 포인터 대신 PrimaryAssetId("Item:<에셋 이름>")로 가리킨다.
 * Count ≤ 0이거나 ItemId가 무효면 빈 칸이다.
 */
USTRUCT(BlueprintType)
struct RA_API FItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (AllowedTypes = "Item"))
	FPrimaryAssetId ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 Count = 0;

	bool IsEmpty() const { return Count <= 0 || !ItemId.IsValid(); }
	/** 빈 칸끼리는 같다 */
	bool IsSameAs(const FItemStack& Other) const
	{
		return (IsEmpty() && Other.IsEmpty()) || (ItemId == Other.ItemId && Count == Other.Count);
	}
	void Clear() { ItemId = FPrimaryAssetId(); Count = 0; }
};

/** 탐사 중 아이템이 들어가는 곳 (README 6.1) */
UENUM(BlueprintType)
enum class EInventorySection : uint8
{
	/** 탐사 배낭: 사망하면 전부 잃는다 */
	Backpack,
	/** 안전 주머니: 사망해도 보존한다 */
	SafePouch,
	/**
	 * 퀵슬롯(키 1·2·3, 2026-11-30 사용자 결정): 쓸 수 있는 소모품(UseAbility가 있는 Consumable)만 올린다.
	 * 어느 소모품이든 어느 칸에나 올릴 수 있다. 배낭과 같이 사망하면 잃는다(M2-6).
	 */
	QuickSlot,
};

/** 배낭·안전 주머니 내용 그대로 (칸 순서 유지). 귀환 정산(M2-6)과 출정 준비물(M2-3)에 쓴다 */
USTRUCT(BlueprintType)
struct RA_API FInventorySnapshot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FItemStack> Backpack;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FItemStack> SafePouch;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FItemStack> QuickSlots;

	/** 세 구역의 칸 수와 칸 내용이 모두 같은지 */
	bool IsSameAs(const FInventorySnapshot& Other) const
	{
		auto Same = [](const TArray<FItemStack>& A, const TArray<FItemStack>& B)
		{
			if (A.Num() != B.Num())
			{
				return false;
			}
			for (int32 Index = 0; Index < A.Num(); ++Index)
			{
				if (!A[Index].IsSameAs(B[Index]))
				{
					return false;
				}
			}
			return true;
		};
		return Same(Backpack, Other.Backpack) && Same(SafePouch, Other.SafePouch) && Same(QuickSlots, Other.QuickSlots);
	}
};
