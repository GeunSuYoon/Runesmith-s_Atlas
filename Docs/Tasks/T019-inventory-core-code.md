# T019 아이템·인벤토리 본체와 부산물 획득
- 마일스톤: M2-5
- 담당: Codex
- 브랜치: feat-inventory-core
- 먼저 읽을 것: README.md 4.3·6.1·6.3, Docs/Rules/Architecture.md "탐사 배낭·아이템 (M2-5)" 결정과 `UInventoryComp`·`UItemDefinitionDA`·`ALootDropAct` 항목

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/InventoryData.h` — `FItemStack`, `EInventorySection`, `FInventorySnapshot` (완성, 수정 없음)
- `RA/Source/RA/Public/Data/ItemDefinitionDA.h` / `Private/Data/ItemDefinitionDA.cpp`
- `RA/Source/RA/Public/Component/InventoryComp.h` / `Private/Component/InventoryComp.cpp`
- `RA/Source/RA/Public/Item/LootDropAct.h` / `Private/Item/LootDropAct.cpp` (획득 부분)
- `RA/Source/RA/Public/Data/ExpeditionData.h` — `FExpeditionLaunch::Loadout`, `FExpeditionResult::Inventory` (완성, 수정 없음)
- `APlayerChar::InventoryComp`(기본 서브오브젝트)는 이미 붙어 있다.

선언과 시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `UItemDefinitionDA::Resolve(ItemId)`: 무효 ID면 nullptr. `UAssetManager::Get().GetPrimaryAssetPath(ItemId)` → `TryLoad()` → `Cast<UItemDefinitionDA>`. 실패하면 `LogRA` 경고 한 번(같은 ID는 반복 경고하지 않아도 된다)과 nullptr.
2. `UInventoryComp` 전체 (헤더 "동작 계약" 그대로):
   - `BeginPlay`: 칸 배열 크기 맞추기 → 출정 중이면 `UExpeditionSubsys::GetActiveLaunch().Loadout`, 아니면 `TestStartingItems`를 `AddItem`.
   - `AddItem`·`CanAddAny`: `MaxStack`, `MaxPerExpedition`(두 구역 합 `CountItem`) 지키기. 같은 아이템 칸부터 채우고, 그다음 배낭 빈 칸. 안전 주머니에는 자동으로 넣지 않는다.
   - `TryPickup`·`ReplaceWithDrop`: 일부만 들어가면 `Drop->SetCount(남은 수)`, 다 들어가면 `Drop->Destroy()`. 한도 때문이 아닌데 하나도 못 넣으면 `OnPickupBlocked.Broadcast(Drop)`.
   - `DiscardSlot`·`MoveSlot`·`SetSlotBonus`·`GetSnapshot`·`CountItem`.
   - `UseQuickSlot`·`UseSlot`: 주인 ASC(`UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner())`). `State.Dead`면 false. 아이템마다 `FGameplayAbilitySpec(UseAbility, 1, INDEX_NONE, 정의)`로 한 번만 `GiveAbility`(`GrantedUseAbilities`). **1개를 먼저 빼고** `TryActivateAbility(핸들)`, 실패하면 되돌린다. 성공하면 `OnInventoryChanged`.
   - 모든 변경은 `BroadcastChanged()` 한 번. 로그는 `LogRA`에 `[Inventory]` 접두사(넣음·파기·사용·실패 이유).
3. `ALootDropAct` 획득(E로만 줍는다, 밟아도 줍지 않는다): `CanInteract_Implementation`(폰에 `UInventoryComp`가 있고 Count > 0), `Interact_Implementation`(→ `TryPickup(this)`), `SetCount`(0 이하면 `Destroy`). 이미 지워지는 중(`IsActorBeingDestroyed`)이면 아무것도 하지 않는다.
4. `UExpeditionSubsys::FinishExpedition`: 폰에 `UInventoryComp`가 있으면 `GetSnapshot()`을 받아
   - 생존: `PendingResult.Inventory`에 그대로.
   - 사망: 지금은 아무것도 남기지 않는다(안전 주머니 보존은 M2-6). 이 분기에 `// M2-6: SafePouch 보존` 주석만 남긴다.
   - 이미 있는 임시 룬 비우기 순서 뒤에 넣는다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Data/ItemDefinitionDA.cpp`
- `RA/Source/RA/Private/Component/InventoryComp.cpp`
- `RA/Source/RA/Private/Item/LootDropAct.cpp`
- `RA/Source/RA/Private/Subsystem/ExpeditionSubsys.cpp` (`FinishExpedition`만)

## 데이터
- 아이템 정의 에셋 `DA_Item_<이름>`(에셋 타입 `Item`, `DefaultGame.ini`에 스캔 등록됨)은 T022(Gemini)가 만든다.
- 드롭 테이블 `ItemId`는 `Item:DA_Item_<이름>` 형식으로 T022가 고친다.

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 수치(칸 수·스택·한도)가 하드코딩되지 않음 (컴포넌트 기본값·아이템 정의)
- [ ] 코드에 아이템 이름이 없음
- [ ] (사용자 확인 필요) 테스트 013에서 부산물 옆에서 E를 누르면 배낭에 들어가고 같은 아이템은 `MaxStack`까지 한 칸에 쌓인다. 밟기만 하면 줍지 않는다
- [ ] (사용자 확인 필요) 배낭이 가득 차면 `OnPickupBlocked`가 오고 바닥 아이템은 남는다(로그 `[Inventory]`)

## 에디터에서 해야 할 일
- 없음(T022에서 에셋과 테스트 013을 만든다). 필요한 것을 찾으면 여기에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
