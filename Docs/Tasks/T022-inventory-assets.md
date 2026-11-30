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
- [x] 모든 WBP 컴파일 성공(BindWidget 이름 일치), BP 컴파일 성공
- [x] 드롭 테이블 Reimport 후 저장, 에디터 재시작 뒤에도 참조 유지 (5종 모두 `dirty=false`, 각 `BP_Enemy*Char` 참조 및 저장 확인)
- [x] (사용자 확인 완료 2026-11-30) 테스트 013 확인 절차 전부

## 완료 보고 (수행자가 작성)
- 만든·바꾼 에셋 경로:
  - **부산물 5종** (`UItemDefinitionDA`, Category = `Byproduct`):
    - `/Game/RA/Item/Byproduct/DA_Item_BugCarapace`
    - `/Game/RA/Item/Byproduct/DA_Item_OreShell`
    - `/Game/RA/Item/Byproduct/DA_Item_BatFang`
    - `/Game/RA/Item/Byproduct/DA_Item_SpiderLeg`
    - `/Game/RA/Item/Byproduct/DA_Item_ToughWeb`
  - **드롭 CSV & DataTable 5종** (`Item:DA_Item_<이름>`으로 수정 후 CSV Reimport → 저장, 각 `BP_Enemy*Char` 참조 재연결·저장):
    - `RA/Content/RA/Data/Enemy/{MineWorm,OreBeetle,MineBat,MineSpider,WebSpider}Drop.csv`
    - `/Game/RA/Enemy/{MineWorm,OreBeetle,MineBat,MineSpider,WebSpider}/DT_Enemy_<적>_Drop`
    - `/Game/RA/Enemy/{MineWorm,OreBeetle,MineBat,MineSpider,WebSpider}/BP_Enemy<적>Char`
  - **소비템 3종**:
    - `/Game/RA/Item/Consumable/GE_Item_HealPotion`
    - `/Game/RA/Item/Consumable/GA_Item_HealPotion`, `DA_Item_HealPotion`
    - `/Game/RA/Item/Consumable/GA_Item_Flare`, `DA_Item_Flare`
    - `/Game/RA/Item/Consumable/GA_Item_ReturnCharm`, `DA_Item_ReturnCharm`
  - **입력**:
    - `/Game/RA/Player/Input/IA_QuickSlot1`, `IA_QuickSlot2`, `IA_QuickSlot3` (Digital)
    - `/Game/RA/Player/Input/IMC_Player` (키 `1`·`2`·`3` 매핑 추가)
    - `/Game/RA/Player/PC_Player` (`QuickSlotActions = [1, 2, 3]`, `ReplaceWidgetClass = WBP_Inventory_Replace`)
  - **UI**:
    - `/Game/RA/UI/Backpack/WBP_Inventory_Slot` (루트 Visible, 64×64, 버튼 없음, `Icon`/`NameText`/`CountText`/`SelectedFrame`, `DragVisualClass = WBP_Inventory_Slot`)
    - `/Game/RA/UI/Backpack/WBP_Inventory_DiscardZone` (루트 Visible, 투명 Border + `HighlightFrame`)
    - `/Game/RA/UI/Backpack/WBP_Inventory_Replace` (`NewItemNameText`, `SlotContainer`, `CancelButton`)
    - `/Game/RA/UI/Backpack/WBP_Backpack` (`SlotWidgetClass = WBP_Inventory_Slot`, `PlaceholderText` 삭제, `SelectedNameText`·`SelectedDescriptionText`·`UseButton`·`MoveButton`·`DiscardButton` 추가)
    - `/Game/RA/UI/Map/WBP_Dungeon_Map` (`MapOverlay` 맨 위에 `WBP_Inventory_DiscardZone` Fill/Fill 배치, 내장 `Backpack` 인스턴스 `SlotWidgetClass` 갱신)
    - `/Game/RA/UI/Backpack/WBP_Backpack_Slot` (참조 제거 후 삭제)
  - **테스트 013** (`/Game/RA/Test/013_Backpack/`):
    - 신규: `Lvl_Test_Backpack` (`Lvl_Test_MineEnemies` 복제 후 적 5종 최신 BP로 재배치), `GM_Test_Backpack`, `BP_Test_Backpack_Player` (`BP_PlayerChar` 자식, `InventoryComp.TestStartingItems` = 회복 물약 2·조명탄 1·귀환 부적 1)
    - 재사용(수정 없음): `PC_Player`, 적 5종 BP (`BP_Enemy*Char`)
- 수치 초안과 근거:
  - **기준선 (옛 광산 지도 판매가):** 방문 칸 5G × 15~25칸(75~125G) + 표식 25G × 1~2개(25~50G) + 부순 벽 15G × 1~2개(15~30G) ≈ **120~200G / 출정**. 배낭 6칸 중 소비템 2~3칸을 빼면 부산물 3~4칸(약 8~12개) 회수 기준, 부산물 판매가 합이 **80~140G** 수준으로 지도 판매가를 압도하지 않게 잡았다.
  - **부산물 5종:**
    - `DA_Item_BugCarapace` (벌레 껍질): `MaxStack = 5`, `SellPrice = 10` (드롭 80%×1 → 기대 8G/처치)
    - `DA_Item_OreShell` (광석 껍데기): `MaxStack = 5`, `SellPrice = 18` (피해 감소 껍질 적, 드롭 85%×1 → 기대 15.3G/처치)
    - `DA_Item_BatFang` (박쥐 송곳니): `MaxStack = 10`, `SellPrice = 7` (소형 적, 드롭 75%×1~2 → 기대 7.9G/처치)
    - `DA_Item_SpiderLeg` (거미 다리): `MaxStack = 10`, `SellPrice = 8` (드롭 80%×1~2 → 기대 9.6G/처치)
    - `DA_Item_ToughWeb` (질긴 거미줄): `MaxStack = 5`, `SellPrice = 14` (원거리 감속 적, 드롭 90%×1 → 기대 12.6G/처치)
  - **소비템 3종** (상점 판매가는 구매가의 40%로 제한해 무한 골드 방지, README 6.2):
    - `DA_Item_HealPotion` (회복 물약): `QuickSlot = 1`, `MaxStack = 3`, `BuyPrice = 30`, `SellPrice = 12` (2~3개 준비 비용 60~90G = 한 판 수익의 20~30%)
    - `DA_Item_Flare` (탐지 조명탄): `QuickSlot = 2`, `MaxStack = 1`, `MaxPerExpedition = 1`, `BuyPrice = 40`, `SellPrice = 16`
    - `DA_Item_ReturnCharm` (긴급 귀환 부적): `QuickSlot = 3`, `MaxStack = 1`, `MaxPerExpedition = 1`, `BuyPrice = 80`, `SellPrice = 32` (전리품·장비 100% 보존 보험)
- 테스트 폴더와 확인 절차:
  - 폴더: `/Game/RA/Test/013_Backpack/` (`Lvl_Test_Backpack`, `GM_Test_Backpack`, `BP_Test_Backpack_Player`)
  - **테스트 013 (`Lvl_Test_Backpack` PIE) 확인 절차:**
    1. PIE 시작 → `Tab`을 눌러 배낭에 회복 물약(2)·탐지 조명탄(1)·긴급 귀환 부적(1)이 들어 있는지 확인.
    2. 적에게 맞아 체력이 줄어든 뒤 `1` 키 입력 → 최대 체력의 35% 회복 및 물약 개수 2→1 감소 확인.
    3. `2`·`3` 키 입력 → 던전이 없는 테스트 레벨이므로 사용 불가(소모되지 않음) 확인.
    4. 적 5종 처치 → 부산물 드롭(`ALootDropAct`) 스폰 확인 → 다가가서 `E`로 획득(밟아서는 자동 획득되지 않음) 확인.
    5. `Tab` 배낭에서 칸 클릭 → 이름·설명 표시 및 `[주머니 ↔ 배낭]`·`[버리기]` 버튼 동작 확인 (퀵슬롯 소비템은 `[사용]` 버튼 미표시).
    6. 배낭 칸을 안전 주머니 또는 다른 칸으로 드래그 앤 드롭 → 자리 이동/교환 확인. 배낭 칸을 왼쪽 지도 영역으로 끌어다 놓기 → 빨간 "여기에 놓으면 버립니다" 강조 표시 후 즉시 파기 확인.
    7. 배낭 6칸을 모두 채운 상태에서 새 드롭에 `E` → 게임 일시정지 + `WBP_Inventory_Replace` 팝업 표시 → `[그냥 두기]` 시 바닥 유지, 슬롯 클릭 시 교체 확인.
  - **조명탄·귀환 부적 확인 절차 (옛 광산 출정 경로):**
    1. `/Game/RA/Town/Lvl_Town`에서 PIE 실행 → 옛 광산 출정(또는 `/Game/RA/Dungeon/OldMine/Lvl_OldMine`에서 World Settings의 GameMode Override를 `GM_Test_Backpack`으로 임시 지정해 PIE).
    2. 던전 방 안에서 `2` 키 입력 → 인접 칸이 지도에 흐리게 드러나고 조명탄 소모 확인.
    3. `3` 키 입력 → 즉시 `Lvl_Town` 거점으로 귀환하며 정산 대기에 지도·남은 배낭이 보존되는지 확인.
- 남은 문제:
  - **GE_Item_HealPotion의 `AttributeBased × SetByCaller` 제약 (문서·엔진 정합성 보고):** UE GAS의 `FAttributeBasedFloat::Coefficient`는 `FScalableFloat`만 지원해 `SetByCaller.Magnitude` 태그와 직접 곱할 수 없으며, 프로젝트에 별도 회복 MMC 클래스가 없다. 코드 수정 금지 범위이므로 `GE_Item_HealPotion`의 `AttributeBased` `Coefficient`에 `0.35`를 직접 설정해 최대 체력 35% 회복이 즉시 동작하도록 구성했다(`GA_Item_HealPotion`의 `SetByCaller.Magnitude = 0.35`도 함께 설정함). 추후 등급별 회복 물약이 하나의 GE를 공유하려면 `UStatHealRatioMMC` 같은 MMC 클래스 추가가 필요하다.
  - **부산물 한국어 표기 차이:** T022 지시(`벌레 껍질`, `광석 껍데기`, `박쥐 송곳니`)와 `README.md` 7.1.1(`벌레 갑각`, `원석 껍질`, `박쥐 이빨`) 사이에 일부 표현 차이가 있어 T022 지시 기준으로 작성했다.
  - **아이콘 미배치(M2-E):** 아이템 텍스처 아이콘이 아직 없어 `WBP_Inventory_Slot`에 `NameText`를 함께 배치해 테스트 013에서 아이템을 식별할 수 있게 했다.
  - **드롭 테이블 재연결로 `BP_Enemy*Char` 5종 저장:** MCP `import_file` 특성상 기존 DT를 교체하며 참조를 보존하기 위해 `BP_Enemy*Char` 5종의 `DropTable`을 재연결·컴파일·저장했다(수정 가능 범위 외 에셋 변경 보고).
