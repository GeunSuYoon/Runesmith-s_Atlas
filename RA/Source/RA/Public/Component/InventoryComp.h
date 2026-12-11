#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/InventoryData.h"
#include "GameplayAbilitySpecHandle.h"
#include "InventoryComp.generated.h"

class ALootDropAct;
class UItemDefinitionDA;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
/** 배낭이 가득 차 주울 수 없을 때. 교체 팝업(README 6.1)을 띄울 쪽(ARAPC)이 듣는다 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPickupBlocked, ALootDropAct*, Drop);

/**
 * 탐사 배낭 + 안전 주머니 (M2-5, README 4.3·6.1·6.3). APlayerChar에 붙는다. 본문 T019.
 * 칸 하나 = FItemStack 하나(같은 아이템은 MaxStack까지 한 칸에 쌓인다). 줍기는 E(ALootDropAct), 정리는 배낭 화면의
 * 드래그 앤 드롭(칸끼리 MoveSlot, 지도 쪽에 놓으면 DiscardSlot, 2026-11-26 사용자 결정).
 * 출정 동안만 쓰는 상태다. 레벨을 옮길 때 UExpeditionSubsys가 GetSnapshot으로 옮긴다(귀환 정산 M2-6).
 *
 * 동작 계약
 * - BeginPlay: 칸 배열을 GetBackpackSlotCount()·GetSafePouchSlotCount() 크기의 빈 칸으로 만든다.
 *   UExpeditionSubsys::IsExpeditionActive()면 GetActiveLaunch().Inventory(거점 인벤토리)를 같은 구역·같은 칸에 그대로 넣고(M3-4),
 *   아니면(테스트 레벨) TestStartingItems를 AddItem으로 넣는다.
 * - 거점 동기화(BindTownInventory, M3-4): 칸 = FTownState::CarriedInventory. 아래 BindTownInventory 주석.
 * - AddItem(ItemId, Count): 정의가 없으면 0. MaxPerExpedition이 있으면 지금 든 개수(두 구역 합)로 남은 한도까지만.
 *   배낭의 같은 아이템 칸에 MaxStack까지 채운 뒤 배낭 빈 칸 앞에서부터 채운다(안전 주머니에는 자동으로 넣지 않는다).
 *   넣은 개수를 반환하고, 1개 이상이면 OnInventoryChanged.
 * - CanAddAny(ItemId): AddItem이 1개 이상 넣을 수 있는지(상태는 바꾸지 않는다).
 * - TryPickup(Drop): Drop의 아이템을 AddItem. 다 넣으면 Drop을 지우고 true. 일부만 넣으면 Drop의 개수를 줄이고 false.
 *   하나도 못 넣었는데 한도(MaxPerExpedition) 때문이 아니면 OnPickupBlocked(Drop)을 보내고 false.
 * - 퀵슬롯 구역(EInventorySection::QuickSlot, GetQuickSlotCount 칸, 2026-11-30 사용자 결정): 쓸 수 있는 소모품
 *   (UItemDefinitionDA::IsUsableConsumable)만 놓인다. MoveSlot이 다른 아이템이 들어가는 이동을 막는다.
 *   AddItem·TryPickup은 퀵슬롯의 같은 아이템 칸에 먼저 쌓고(빈 퀵슬롯 칸에는 자동으로 넣지 않는다) 그다음 배낭에 넣는다.
 * - ReplaceWithDrop(Section, Index, Drop): 그 칸의 아이템을 Drop 자리에 같은 드롭 클래스로 떨어뜨리고(2026-11-30 사용자 결정) Drop을 넣는다(TryPickup).
 *   교체 팝업에서 고른 칸.
 * - DiscardSlot(Section, Index): 그 칸을 즉시 파기한다(바닥에 떨어뜨리지 않는다, README 6.1). 배낭 화면에서 칸을 지도 쪽으로 끌어 놓을 때 부른다.
 * - MoveSlot(FromSection, FromIndex, ToSection, ToIndex): 두 칸을 맞바꾼다. 같은 아이템이면 To에 MaxStack까지 합치고 남은 것은 From에 둔다.
 * - UseQuickSlot(N): 퀵슬롯 구역의 N - 1번 칸을 UseSlot(키 1·2·3).
 * - UseSlot(Section, Index): 정의의 UseAbility를 주인 ASC에 SourceObject = 정의로 아이템마다 한 번만 부여(GrantedUseAbilities 캐시)하고
 *   1개를 먼저 뺀 뒤(OnInventoryChanged는 아직 보내지 않는다) TryActivateAbility. 실패하면 되돌리고 false, 성공하면 OnInventoryChanged 후 true.
 *   먼저 빼는 이유: 귀환 부적처럼 활성화 안에서 스냅샷을 찍는 어빌리티가 소모된 상태를 보게 한다.
 * - SetSlotBonus(Backpack, SafePouch): 방어구 보너스(README 4.2, M2-2). 칸 수가 늘면 빈 칸을 더하고,
 *   줄면 뒤 칸부터 빼되 들어 있던 아이템은 파기한다.
 * - GetSnapshot / CountItem / GetSlots / GetSlot.
 * 칸 내용이 바뀌는 모든 경로는 OnInventoryChanged를 한 번 보낸다. 변화와 실패 이유는 LogRA "[Inventory]".
 */
UCLASS(ClassGroup = (RA), meta = (BlueprintSpawnableComponent))
class RA_API UInventoryComp : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComp();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItem(FPrimaryAssetId ItemId, int32 Count);

	/**
	 * AddItem과 같지만 쓸 수 있는 소모품이면 빈 퀵슬롯에도 먼저 넣는다(퀵슬롯 같은 아이템 → 빈 퀵슬롯 → 배낭).
	 * 튜토리얼 퀵슬롯 단계 지급용 (2026-12-03). 소모품이 아니면 AddItem과 같다
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItemToQuickSlot(FPrimaryAssetId ItemId, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool CanAddAny(FPrimaryAssetId ItemId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool TryPickup(ALootDropAct* Drop);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ReplaceWithDrop(EInventorySection Section, int32 Index, ALootDropAct* Drop);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool DiscardSlot(EInventorySection Section, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveSlot(EInventorySection FromSection, int32 FromIndex, EInventorySection ToSection, int32 ToIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool UseQuickSlot(int32 QuickSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool UseSlot(EInventorySection Section, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetSlotBonus(int32 BackpackBonus, int32 SafePouchBonus);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	FInventorySnapshot GetSnapshot() const;

	/** 두 구역을 합친 그 아이템 개수 */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 CountItem(FPrimaryAssetId ItemId) const;

	/**
	 * 거점 인벤토리 동기화 (M3-4 사용자 결정: 거점 인벤토리 = 탐사 배낭). 거점 PC(ARAPC::bSyncTownInventory)가 폰을 잡을 때 부른다.
	 * 출정 중이면 아무것도 안 한다. 칸을 UTownSubsys::GetCarriedInventory로 채우고(칸 수도 그 크기), 거점 상태가 바뀔 때마다 다시 읽는다.
	 * 이 컴포넌트에서 칸이 바뀌면(칸끼리 옮기기·사용·줍기) UTownSubsys::SetCarriedInventory로 거점 상태에 쓴다.
	 * 동기화 중 DiscardSlot은 파기하지 않고 창고로 되돌린다(UTownSubsys::MoveCarriedToStorage).
	 */
	void BindTownInventory();

	bool IsTownSynced() const { return bTownSynced; }

	const TArray<FItemStack>& GetSlots(EInventorySection Section) const;

	/** 범위 밖이면 빈 칸 */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	FItemStack GetSlot(EInventorySection Section, int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetBackpackSlotCount() const { return BaseBackpackSlots + BackpackSlotBonus; }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetSafePouchSlotCount() const { return BaseSafePouchSlots + SafePouchSlotBonus; }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetQuickSlotCount() const { return QuickSlotCount; }

	/** 그 아이템을 그 구역에 놓을 수 있는지(퀵슬롯은 쓸 수 있는 소모품만, 빈 칸은 어디든) */
	static bool CanPlaceInSection(const FItemStack& Stack, EInventorySection Section);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnPickupBlocked OnPickupBlocked;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 기본 배낭 칸 수 (README 6.1) */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "0"))
	int32 BaseBackpackSlots = 6;

	/** 기본 안전 주머니 칸 수 (README 6.1) */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "0"))
	int32 BaseSafePouchSlots = 1;

	/** 퀵슬롯 칸 수 (README 3장 키 1·2·3). 입력은 ARAPC::QuickSlotActions에서 같은 수만큼 지정한다 */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "0"))
	int32 QuickSlotCount = 3;

	/** 출정 없이 레벨을 바로 Play할 때(테스트) 처음 넣을 아이템 */
	UPROPERTY(EditAnywhere, Category = "Inventory|Test")
	TArray<FItemStack> TestStartingItems;

private:
	TArray<FItemStack>& GetMutableSlots(EInventorySection Section);
	void BroadcastChanged();

	UFUNCTION()
	void HandleTownStateChanged();

	/** 거점 인벤토리를 칸에 다시 읽는다(다르면 OnInventoryChanged, 거점에 다시 쓰지 않는다) */
	void PullFromTown();

	bool bTownSynced = false;
	bool bApplyingTown = false;

	UPROPERTY(Transient)
	TArray<FItemStack> BackpackSlots;

	UPROPERTY(Transient)
	TArray<FItemStack> SafePouchSlots;

	UPROPERTY(Transient)
	TArray<FItemStack> QuickSlots;

	int32 BackpackSlotBonus = 0;
	int32 SafePouchSlotBonus = 0;

	/** 아이템별로 부여한 사용 어빌리티 (키 = ItemId) */
	TMap<FPrimaryAssetId, FGameplayAbilitySpecHandle> GrantedUseAbilities;
};
