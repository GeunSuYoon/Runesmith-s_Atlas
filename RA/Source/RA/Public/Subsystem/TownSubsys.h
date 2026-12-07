#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/ExpeditionData.h"
#include "TownSubsys.generated.h"

class UExpeditionSubsys;
class UItemDefinitionDA;
class URecipeDefinitionDA;
class UShopDefinitionDA;

DECLARE_LOG_CATEGORY_EXTERN(LogTown, Log, All);

/** 제작할 수 없는 이유 (대장간 화면 표시용). 앞에서부터 처음 걸리는 것 하나 */
UENUM(BlueprintType)
enum class ECraftBlockReason : uint8
{
	None,
	/** 출정 중이거나 정산 대기 중 (거점 자산은 거점이 한가할 때만 바꾼다) */
	TownBusy,
	/** 제작식이 해금되지 않았다 */
	RecipeLocked,
	/** 결과 룬이 해금되지 않았다 (README 5장) */
	RuneLocked,
	NotEnoughGold,
	NotEnoughMaterials,
	/** 제작식 데이터가 잘못됐다(결과 ID 무효 등) */
	InvalidRecipe,
};

/**
 * 거점 경제 (M2-3): 보관함 아이템·제작서 해금·대장간 제작·상점 구매/판매·출정 준비물.
 * 상태는 UExpeditionSubsys의 FTownState(GetMutableTownState)에 두고, 바꾸면 UExpeditionSubsys::NotifyTownStateChanged를 부른다.
 * 위젯은 UExpeditionSubsys::OnTownStateChanged를 구독해 다시 그린다. 코드에 아이템·장비·상점 이름이 없다.
 *
 * 공통 계약 (본문 T026)
 * - 바꾸는 함수는 모두 CanUseTown()이 false면 아무것도 하지 않고 false/0을 돌려준다.
 * - 성공하면 NotifyTownStateChanged 한 번, LogTown에 한 줄.
 * - 개수·가격 인자는 1 이상만 받는다. 아이템 정의는 UItemDefinitionDA::Resolve, 제작식은 URecipeDefinitionDA::Resolve.
 * - 골드는 FTownState::Gold. 음수가 되지 않는다(모자라면 실패).
 */
UCLASS()
class RA_API UTownSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** UExpeditionSubsys를 먼저 초기화한다(Collection.InitializeDependency). */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 거점 자산을 바꿀 수 있는가 = UExpeditionSubsys::CanDepart (출정 중도 정산 대기도 아님) */
	UFUNCTION(BlueprintPure, Category = "Town")
	bool CanUseTown() const;

	// ---- 보관함 아이템 (FTownState::TownItems) ----

	/**
	 * 아이템을 보관함에 넣는다(상점 구매·귀환 정산 M2-6·시험 지급이 부른다). CanUseTown을 보지 않는다(정산은 정산 대기 중에도 넣는다).
	 * 한 묶음마다:
	 * 1. 정의의 UnlockRecipes 중 아직 해금되지 않은 것이 있으면 → 그것들을 UnlockedRecipes에 더하고 그 묶음에서 1개를 소비한다
	 *    (남은 개수는 2로 계속 — 같은 제작서가 여러 장이면 첫 장만 해금에 쓰인다).
	 * 2. 남은 개수는 같은 ItemId 줄에 더하고, 없으면 새 줄을 뒤에 붙인다(스택 한도 없음).
	 * 빈 묶음·무효 ID는 건너뛴다. 무엇이든 바뀌었으면 Notify. 해금한 제작식 수를 돌려준다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Items")
	int32 AddTownItems(const TArray<FItemStack>& Items);

	/** 보관함에서 Count개를 뺀다. 모자라면 아무것도 하지 않고 false. 0개가 된 줄은 지운다 */
	UFUNCTION(BlueprintCallable, Category = "Town|Items")
	bool RemoveTownItem(FPrimaryAssetId ItemId, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Town|Items")
	int32 GetTownItemCount(FPrimaryAssetId ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Town|Items")
	const TArray<FItemStack>& GetTownItems() const;

	// ---- 해금 ----

	/** bUnlockedByDefault이거나 UnlockedRecipes에 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Town|Unlock")
	bool IsRecipeUnlocked(FPrimaryAssetId RecipeId) const;

	/** 해금 목록에 더한다(이미 있으면 false). 의뢰 보상(M3-1)도 이것을 부른다. CanUseTown을 보지 않는다 */
	UFUNCTION(BlueprintCallable, Category = "Town|Unlock")
	bool UnlockRecipe(FPrimaryAssetId RecipeId);

	UFUNCTION(BlueprintPure, Category = "Town|Unlock")
	bool IsRuneUnlocked(FPrimaryAssetId RuneId) const;

	/** 룬 영구 해금(이미 있으면 false). 해금률 누적(M2-6)이 100%가 되면 부른다. CanUseTown을 보지 않는다 */
	UFUNCTION(BlueprintCallable, Category = "Town|Unlock")
	bool UnlockRune(FPrimaryAssetId RuneId);

	// ---- 룬 제작법 해금률 (M2-6, 본문 T030, README 5장) ----

	/** 누적 해금률 0~1. 해금된 룬은 1, 기록이 없으면 0 (FTownState::RuneUnlockProgress) */
	UFUNCTION(BlueprintPure, Category = "Town|Unlock")
	float GetRuneUnlockProgress(FPrimaryAssetId RuneId) const;

	/**
	 * 무사 귀환 한 번에 이 룬 하나가 더하는 해금률 = UTownDS::RuneUnlockTable의 행(행 이름 = RuneId.PrimaryAssetName)의 ProgressPerReturn.
	 * 테이블·행이 없으면 0(경고 로그 한 번).
	 */
	UFUNCTION(BlueprintPure, Category = "Town|Unlock")
	float GetRuneProgressPerReturn(FPrimaryAssetId RuneId) const;

	/**
	 * 귀환 때 임시 소켓에 끼고 있던 룬들(같은 룬 여러 개면 여러 번 들어 있다, 2026-12-02 사용자 결정: 개수만큼)로 해금률을 쌓는다.
	 * 이미 해금된 룬·무효 ID·증가량 0인 룬은 건너뛴다. 룬마다 Before = 처음 값, 진행률 += 증가량 × 개수.
	 * 1 이상이 되면 UnlockRune → RuneUnlockProgress에서 키를 지우고 After = 1, bUnlocked = true. 아니면 After = 새 값으로 저장.
	 * 결과는 룬마다 한 줄(처음 나온 순서). CanUseTown을 보지 않는다(정산 대기 중에도 쌓는다). 바뀐 것이 있으면 Notify 한 번.
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Unlock")
	TArray<FRuneUnlockChange> AddRuneUnlockProgress(const TArray<FPrimaryAssetId>& HeldRuneIds);

	// ---- 대장간 ----

	/**
	 * 대장간에 보일 제작식 = URecipeDefinitionDA::GetAllRecipeIds 중 IsRecipeUnlocked인 것(순서 유지).
	 * 결과 룬이 잠긴 룬 제작식도 보인다(GetCraftBlockReason = RuneLocked로 회색 표시).
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Forge")
	TArray<FPrimaryAssetId> GetVisibleRecipes() const;

	/** 지금 제작할 수 없는 이유. 제작식이 없으면 InvalidRecipe. 순서: TownBusy → InvalidRecipe → RecipeLocked → RuneLocked → NotEnoughGold → NotEnoughMaterials */
	UFUNCTION(BlueprintCallable, Category = "Town|Forge")
	ECraftBlockReason GetCraftBlockReason(FPrimaryAssetId RecipeId) const;

	/**
	 * 제작. GetCraftBlockReason이 None일 때만: 골드와 재료를 빼고 결과를 만든다.
	 * - Weapon: FWeaponInstance{새 Guid, OutputId, OutputGrade, PermanentRunes = 그 등급 PermanentSlots칸의 무효 ID} → OwnedWeapons 뒤에
	 * - Armor: FArmorInstance{새 Guid, OutputId, OutputGrade} → OwnedArmors 뒤에
	 * - Rune: OwnedRunes에 OutputId 하나
	 * 장착은 바꾸지 않는다. 성공하면 true.
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Forge")
	bool Craft(FPrimaryAssetId RecipeId);

	/**
	 * 이 제작식 결과물을 지금 몇 개 가졌는지(M2-7, 사용자 요청 12-02: 모르고 여러 개 만들지 않게 대장간에 표시).
	 * - Weapon·Armor: 보유 장비 중 결과 ID와 등급이 같은 것(장착 중 포함)
	 * - Rune: 보유 룬(OwnedRunes) + 무기 영구 칸에 낀 같은 룬
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Forge")
	int32 GetOwnedCraftOutputCount(FPrimaryAssetId RecipeId) const;

	// ---- 상점 ----

	/** 이 상점 누적 지출 (ShopSpent[상점 ID], 없으면 0) */
	UFUNCTION(BlueprintPure, Category = "Town|Shop")
	int32 GetShopSpent(const UShopDefinitionDA* Shop) const;

	/**
	 * 구매. Shop->Entries에 ItemId가 있고 해금(누적 지출 ≥ RequiredSpent)됐고 BuyPrice > 0이고 골드 ≥ BuyPrice × Count일 때만.
	 * 골드를 빼고 ShopSpent[상점] += 지불액, AddTownItems({ItemId, Count}). 성공하면 true.
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Shop")
	bool BuyItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count);

	/** 보관함 아이템 판매. Shop->bBuysItems, SellPrice > 0, 보유 ≥ Count일 때만. 받은 골드(실패 0) */
	UFUNCTION(BlueprintCallable, Category = "Town|Shop")
	int32 SellItem(const UShopDefinitionDA* Shop, FPrimaryAssetId ItemId, int32 Count);

	/**
	 * 장비·룬 판매가 = FloorToInt(제작식 GetCraftValue × UTownDS::EquipmentSellRatio).
	 * 제작식은 URecipeDefinitionDA::FindRecipeForOutput(Weapon/Armor + ID + 등급, Rune + ID). 없으면 0(팔 수 없다).
	 */
	UFUNCTION(BlueprintPure, Category = "Town|Shop")
	int32 GetWeaponSellPrice(FGuid WeaponId) const;

	UFUNCTION(BlueprintPure, Category = "Town|Shop")
	int32 GetArmorSellPrice(FGuid ArmorId) const;

	UFUNCTION(BlueprintPure, Category = "Town|Shop")
	int32 GetRuneSellPrice(FPrimaryAssetId RuneId) const;

	/**
	 * 무기 판매. Shop->bBuysEquipment, 장착 무기가 아님, 판매가 > 0일 때만.
	 * 낀 영구 룬은 먼저 OwnedRunes로 돌려보낸다(룬은 팔리지 않는다). 무기를 OwnedWeapons에서 지우고 골드를 더한다. 받은 골드(실패 0)
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Shop")
	int32 SellWeapon(const UShopDefinitionDA* Shop, FGuid WeaponId);

	/** 방어구 판매. 장착 방어구가 아니고 판매가 > 0일 때만 */
	UFUNCTION(BlueprintCallable, Category = "Town|Shop")
	int32 SellArmor(const UShopDefinitionDA* Shop, FGuid ArmorId);

	/** 보유 영구 룬(무기에 끼지 않은 OwnedRunes) 하나 판매. 판매가 > 0일 때만 */
	UFUNCTION(BlueprintCallable, Category = "Town|Shop")
	int32 SellRune(const UShopDefinitionDA* Shop, FPrimaryAssetId RuneId);

	// ---- 거점 인벤토리 (FTownState::CarriedInventory = 다음 출정의 탐사 배낭, M3-4 사용자 결정) ----

	/**
	 * 거점 인벤토리 칸 수. 배낭 = UTownDS::LoadoutBaseSlots + 장착 방어구 BackpackSlotBonus,
	 * 안전 주머니 = UTownDS::CarriedSafePouchSlots + SafePouchSlotBonus, 퀵슬롯 = UTownDS::CarriedQuickSlots.
	 * 던전 UInventoryComp의 기본 칸 + 방어구 보너스와 같게 둔다.
	 */
	UFUNCTION(BlueprintPure, Category = "Town|Inventory")
	void GetCarriedCapacity(int32& OutBackpack, int32& OutSafePouch, int32& OutQuickSlots) const;

	/** 배낭 칸 수 (GetCarriedCapacity의 배낭) */
	UFUNCTION(BlueprintPure, Category = "Town|Inventory")
	int32 GetLoadoutCapacity() const;

	const FInventorySnapshot& GetCarriedInventory() const;

	/** (옛 위젯 호환) 거점 인벤토리의 배낭 구역 칸들 */
	UFUNCTION(BlueprintPure, Category = "Town|Inventory")
	const TArray<FItemStack>& GetPreparedLoadout() const;

	/** 거점 인벤토리 세 구역을 합친 그 아이템 개수 */
	UFUNCTION(BlueprintPure, Category = "Town|Inventory")
	int32 GetCarriedItemCount(FPrimaryAssetId ItemId) const;

	/** 칸 수를 GetCarriedCapacity에 맞추고(줄면 넘친 칸은 보관함으로) 옛 PreparedLoadout을 옮긴다. 바뀌었으면 알린다. 출정 중에는 하지 않는다 */
	void EnsureCarriedInventory();

	/**
	 * 보관함 → 거점 인벤토리 (창고 화면의 끌어 놓기·[인벤토리로]). 소비 분류만. CanUseTown일 때만.
	 * SlotIndex = INDEX_NONE이면 자동(퀵슬롯의 같은 아이템 → 배낭의 같은 아이템 → 배낭 빈 칸, UInventoryComp::AddItem과 같은 순서),
	 * 아니면 그 구역의 그 칸(빈 칸이거나 같은 아이템, 퀵슬롯은 쓸 수 있는 소모품만). MaxStack·MaxPerExpedition 안에서 옮긴 개수(0 = 실패)
	 */
	UFUNCTION(BlueprintCallable, Category = "Town|Inventory")
	int32 MoveStorageToCarried(FPrimaryAssetId ItemId, int32 Count, EInventorySection Section, int32 SlotIndex);

	/** 거점 인벤토리 칸 하나를 통째로 보관함으로 (끌어 놓기·[버리기]). CanUseTown일 때만 */
	UFUNCTION(BlueprintCallable, Category = "Town|Inventory")
	bool MoveCarriedToStorage(EInventorySection Section, int32 SlotIndex);

	/**
	 * 거점의 폰 UInventoryComp가 칸을 바꿨을 때(칸끼리 옮기기·사용·줍기) 그대로 쓴다. 출정 중이면 false.
	 * 세 구역 칸 수가 지금과 다르면 거절(false). 같으면 아무것도 안 하고 true, 다르면 쓰고 알린다.
	 */
	bool SetCarriedInventory(const FInventorySnapshot& Snapshot);

	/** (옛 위젯 호환) = MoveStorageToCarried(ItemId, Count, Backpack, INDEX_NONE) */
	UFUNCTION(BlueprintCallable, Category = "Town|Inventory")
	int32 PrepareLoadoutItem(FPrimaryAssetId ItemId, int32 Count);

	/** (옛 위젯 호환) 거점 인벤토리 배낭 SlotIndex 칸에서 Count개를 보관함으로. 되돌린 개수 */
	UFUNCTION(BlueprintCallable, Category = "Town|Inventory")
	int32 UnprepareLoadoutSlot(int32 SlotIndex, int32 Count);

	/**
	 * 귀환·구출 정산 전용 (M3-4 사용자 결정: 귀환 시 사용 가능 아이템은 창고로 넣지 않는다). 거점 인벤토리를 비운 뒤
	 * Source(귀환 = 배낭·주머니·퀵슬롯 전부, 구출 = 안전 주머니만)의 쓸 수 있는 소모품(IsUsableConsumable)을 **같은 구역·같은 칸**에 다시 넣고,
	 * 그 자리에 못 넣은 것은 자동으로 넣는다(칸이 모자라면 남는다). 넣은 만큼 InOutRecovered에서 빼고(빈 줄 제거) OutKept에 더한다.
	 * 정산 대기 중에도 동작하고 알림은 하지 않는다(정산 끝에 한 번 알린다).
	 */
	void KeepUsableItemsInCarried(const FInventorySnapshot& Source, TArray<FItemStack>& InOutRecovered, TArray<FItemStack>& OutKept);

public:
	virtual void Deinitialize() override;

private:
	UExpeditionSubsys* GetExpedition() const;

	/** EnsureCarriedInventory의 본문(알리지 않는다). 바뀌었으면 true */
	bool NormalizeCarriedInventory();

	/**
	 * 거점 상태가 바뀔 때마다(방어구 교체 등) 거점 인벤토리 칸 수를 맞춘다(EnsureCarriedInventory).
	 * 출정 중에는 하지 않는다. 바꿨으면 다시 Notify한다(두 번째에는 바뀌지 않아 끝난다).
	 */
	UFUNCTION()
	void HandleTownStateChanged();

	UPROPERTY(Transient)
	TObjectPtr<UExpeditionSubsys> Expedition;
};
