# T022 아이템·소비템·배낭 UI 에셋과 테스트 013
- 마일스톤: M2-5
- 담당: Gemini (에디터 MCP)
- 브랜치: feat-inventory-assets
- 선행 조건: T019·T020·T021 머지 후 (WBP 컴파일에 BindWidget 이름이 필요하고, 테스트는 본문이 있어야 동작한다)
- 먼저 읽을 것: README.md 4.3·6.1, Docs/Rules/GenerateRules.md 4장, Docs/Rules/Architecture.md "탐사 배낭·아이템 (M2-5)" 결정

## 구조
- C++ 클래스: `UItemDefinitionDA`, `UItemEffectGA`·`UItemReturnGA`·`UItemFlareGA`, `UInventorySlotWdgt`·`UInventoryReplaceWdgt`·`UBackpackWdgt`, `ARAPC::QuickSlotActions`·`ReplaceWidgetClass`

## 할 일
1. **부산물 5종** `Content/RA/Item/Byproduct/DA_Item_<이름>` (`UItemDefinitionDA`, Category Byproduct): `BugCarapace`(벌레 껍질), `OreShell`(광석 껍데기), `BatFang`(박쥐 송곳니), `SpiderLeg`(거미 다리), `ToughWeb`(질긴 거미줄). `DisplayName`·`Description` 한국어, `MaxStack`·`SellPrice`는 밸런스 초안(부산물 판매가 합이 지도 판매가와 비교해 너무 크지 않게, 근거를 완료 보고에).
2. **드롭 테이블 ID 수정**: `Content/RA/Data/Enemy/*Drop.csv`의 `ItemId`를 `Item:DA_Item_<이름>`으로 고치고 각 `DT_Enemy_<적>_Drop`을 Reimport → 저장.
3. **소비템 3종** `Content/RA/Item/Consumable/`:
   - `GE_Item_HealPotion`(Instant, `Healing` Add = `MaxHealth`(Target, AttributeBased) × `SetByCaller.Magnitude`) + `GA_Item_HealPotion`(`UItemEffectGA`, `SelfEffects` = 그 GE, `SetByCaller.Magnitude` 0.35) + `DA_Item_HealPotion`(Consumable, QuickSlot 1, MaxStack 3, BuyPrice 초안, UseAbility = GA).
   - `GA_Item_Flare`(`UItemFlareGA`, RevealRadius 1, LightDuration 20, LightClass 비움) + `DA_Item_Flare`(QuickSlot 2, MaxStack 1, MaxPerExpedition 1).
   - `GA_Item_ReturnCharm`(`UItemReturnGA`) + `DA_Item_ReturnCharm`(QuickSlot 3, MaxStack 1, MaxPerExpedition 1).
4. **입력**: `Content/RA/Player/Input/IA_QuickSlot1`·`2`·`3`(Digital) → `IMC_Player`에 키 1·2·3 → `PC_Player.QuickSlotActions` = [1, 2, 3].
5. **UI** `Content/RA/UI/Backpack/`:
   - `WBP_Inventory_Slot`(부모 `UInventorySlotWdgt`): 루트 Visible. `SizeBox(64×64)` → `Overlay`[`Border`(어두운 칸 배경) → `Image` `Icon`, `TextBlock` `CountText`(오른쪽 아래), `Border` `SelectedFrame`(테두리, 기본 Collapsed)]. **Button을 넣지 않는다**(칸이 클릭·끌기를 직접 받는다). `NameText`는 넣지 않아도 된다. `DragVisualClass` = `WBP_Inventory_Slot`.
   - `WBP_Inventory_DiscardZone`(부모 `UInventoryDiscardZoneWdgt`): 루트 Visible, 투명 `Border` → `HighlightFrame`(반투명 빨강 + "여기에 놓으면 버립니다", 기본 Collapsed).
   - `WBP_Dungeon_Map`: 지도 `Overlay`(`MapGrid`가 있는 곳)의 맨 위에 `WBP_Inventory_DiscardZone`을 칸 전체 채우기로 넣는다.
   - `WBP_Backpack`(부모 그대로): `SlotWidgetClass` = `WBP_Inventory_Slot`, `PlaceholderText` 삭제 또는 Collapsed, 아래에 `SelectedNameText`·`SelectedDescriptionText`·버튼 `DiscardButton`["버리기"]·`MoveButton`["주머니 ↔ 배낭"]·`UseButton`["사용"] 추가(보이기/숨기기는 C++가 정한다).
   - `WBP_Inventory_Replace`(부모 `UInventoryReplaceWdgt`): 반투명 배경 → `VerticalBox`[안내 "배낭이 가득 찼습니다. 버리고 교체할 슬롯을 선택하세요"(README 6.1 문구), `NewItemNameText`, `SlotContainer`(HorizontalBox 또는 WrapBox), `CancelButton`["그냥 두기"]], `SlotWidgetClass` = `WBP_Inventory_Slot`. `PC_Player.ReplaceWidgetClass` = 이것.
   - 기존 `WBP_Backpack_Slot`은 참조가 없어지면 삭제.
6. **테스트 013** `Content/RA/Test/013_Backpack/` (AGENTS.md 7장): `Lvl_Test_Backpack`(`Lvl_Test_MineEnemies` 복제, 적 5종 그대로), `GM_Test_Backpack`, `BP_Test_Backpack_Player`(`BP_PlayerChar` 자식, `InventoryComp.TestStartingItems` = 회복 물약 2·조명탄 1·귀환 부적 1). 조명탄·귀환 부적 확인용으로 옛 광산 출정 경로도 확인 절차에 적는다.

## 수정 가능한 범위
- 위 에셋 경로와 `Content/RA/Data/Enemy/*Drop.csv`, `DT_Enemy_*_Drop`, `IMC_Player`, `PC_Player`, `WBP_Backpack`, `WBP_Dungeon_Map`
- 코드 수정 없음

## 완료 기준
- [ ] 모든 WBP 컴파일 성공(BindWidget 이름 일치), BP 컴파일 성공
- [ ] 드롭 테이블 Reimport 후 저장, 에디터 재시작 뒤에도 참조 유지
- [ ] (사용자 확인 필요) 테스트 013 확인 절차 전부

## 완료 보고 (수행자가 작성)
- 만든·바꾼 에셋 경로:
- 수치 초안과 근거:
- 테스트 폴더와 확인 절차:
- 남은 문제:
