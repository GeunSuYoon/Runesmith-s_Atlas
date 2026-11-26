# T021 배낭 화면·교체 팝업·퀵슬롯 입력
- 마일스톤: M2-5
- 담당: Codex
- 브랜치: feat-inventory-ui
- 먼저 읽을 것: README.md 3장(조작 키)·6.1, Docs/Rules/Architecture.md "UI" 결정과 "탐사 배낭·아이템 (M2-5)" 결정, `ARAPC` 항목

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Widget/InventorySlotWdgt.h` / `Private/Widget/InventorySlotWdgt.cpp` (버튼 없이 칸이 클릭·끌기를 직접 받는다)
- `RA/Source/RA/Public/Widget/InventorySlotDDO.h` (끌기 연산, 완성)
- `RA/Source/RA/Public/Widget/InventoryDiscardZoneWdgt.h` / `Private/Widget/InventoryDiscardZoneWdgt.cpp`
- `RA/Source/RA/Public/Widget/InventoryReplaceWdgt.h` / `Private/Widget/InventoryReplaceWdgt.cpp`
- `RA/Source/RA/Public/Widget/BackpackWdgt.h` / `Private/Widget/BackpackWdgt.cpp` (M1 빈 칸 동작만 남아 있다)
- `RA/Source/RA/Public/Framework/RAPC.h` (`QuickSlotActions`, `ReplaceWidgetClass`, `OnPossess`, `BindInventory` 등) / `Private/Framework/RAPC.cpp`의 "배낭" 구역 빈 함수
- `UDungeonMapWdgt`는 이미 `SelfHitTestInvisible`이라 배낭 칸이 클릭을 받는다.

선언과 시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `UInventorySlotWdgt` 전체 (헤더 계약). 아이템 정의는 `UItemDefinitionDA::Resolve`(T019). 클릭과 끌기를 칸이 직접 받는다(`DetectDragIfPressed`). 놓기는 칸끼리 `MoveSlot`.
1-1. `UInventoryDiscardZoneWdgt` 전체 (헤더 계약): 칸을 지도 쪽 버리기 구역에 놓으면 `DiscardSlot`(2026-11-26 사용자 결정: 버리기는 드래그 앤 드롭).
2. `UBackpackWdgt` 전체 (헤더 계약). 인벤토리 = `GetOwningPlayerPawn()`의 `UInventoryComp`(`APlayerChar::GetInventoryComp` 또는 `FindComponentByClass`).
3. `UInventoryReplaceWdgt` 전체 (헤더 계약).
4. `ARAPC`:
   - `SetupInputComponent`: `QuickSlotActions[i]`가 있으면 Started → `OnQuickSlot(i + 1)`.
   - `OnQuickSlot`: 3지선다·교체 팝업이 떠 있으면 무시 → 폰 `UInventoryComp::UseQuickSlot`.
   - `OnAttack`: 지도(`MapWidget`)가 떠 있거나 교체 팝업이 떠 있으면 무시. `OnDodge`·`OnInteract`도 교체 팝업이 떠 있으면 무시.
   - `OnPossess`·`BeginPlay`에서 `BindInventory(폰)`, `EndPlay`에서 해제. `HandlePickupBlocked`·`HandleReplaceClosed`·`IsReplaceOpen`: 3지선다 위젯 열고 닫기(`HandleRuneChoiceRequested`/`Resolved`)와 같은 방식(포커스·커서·입력 모드·`bPauseWhileReplace`).
   - 3지선다와 교체 팝업이 동시에 열리지 않게 한다: 3지선다가 떠 있으면 교체 팝업 요청은 무시한다(아이템은 바닥에 남고 E로 다시 주울 수 있다).

## 수정 가능한 파일
- `RA/Source/RA/Private/Widget/InventorySlotWdgt.cpp`, `InventoryDiscardZoneWdgt.cpp`, `InventoryReplaceWdgt.cpp`, `BackpackWdgt.cpp`
- `RA/Source/RA/Private/Framework/RAPC.cpp`

## 데이터
- WBP(`WBP_Inventory_Slot`·`WBP_Inventory_Replace`·`WBP_Backpack` 수정)와 입력(`IA_QuickSlot1~3`, `IMC_Player` 1·2·3)은 T022(Gemini).

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 매 프레임 갱신 없음(인벤토리 변경 이벤트에서만), 문구는 WBP
- [ ] (사용자 확인 필요) Tab 지도 옆 배낭에 아이템 아이콘·개수가 보이고, 칸을 끌어 지도 위에 놓으면 즉시 사라진다(지도 위에 있는 동안 버리기 표시가 보인다)
- [ ] (사용자 확인 필요) 칸을 클릭하고 [버리기]를 누르면 즉시 사라진다
- [ ] (사용자 확인 필요) 퀵슬롯이 없는 소비템을 클릭하면 [버리기]와 [사용]이 함께 보이고, 퀵슬롯(1·2·3) 소비템·부산물은 [버리기]만 보인다
- [ ] (사용자 확인 필요) 칸을 끌어 안전 주머니 칸에 놓으면 옮겨지고, 다시 배낭 칸으로 끌어 오면 돌아온다. [주머니 ↔ 배낭] 버튼도 같다
- [ ] (사용자 확인 필요) 배낭 칸 밖·지도 밖(빈 곳)에 놓으면 아무 일도 없다
- [ ] (사용자 확인 필요) 지도를 연 채 칸을 클릭해도 공격이 나가지 않는다
- [ ] (사용자 확인 필요) 배낭이 가득 찬 채 부산물을 밟으면 교체 팝업이 뜨고, 칸을 고르면 그 칸이 새 아이템으로 바뀐다. 취소하면 바닥에 남는다
- [ ] (사용자 확인 필요) 1·2·3 키로 소비템이 쓰인다

## 에디터에서 해야 할 일
- 없음(T022). 필요한 것을 찾으면 여기에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
