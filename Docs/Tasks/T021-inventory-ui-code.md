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
- [x] 매 프레임 갱신 없음(인벤토리 변경 이벤트에서만), 문구는 WBP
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

- 구현 파일은 요청서에 지정된 위젯 4종과 RAPC의 .cpp 5개다. 기존 헤더 선언을 유지했다.
- Tab을 누르면 지도 옆 배낭이 폰의 인벤토리에서 두 구역을 읽는다. 이후 OnInventoryChanged를 받으면 기존 칸 위젯을 재사용해 이름·아이콘·개수를 갱신한다.
- 칸 클릭으로 선택하거나 해제한다. 선택한 칸은 버튼으로 버리거나 반대 구역으로 옮긴다. UseAbility가 있고 QuickSlot이 0이면 [사용]도 보인다. 드래그는 다른 칸이면 MoveSlot, 지도 버리기 구역이면 DiscardSlot을 호출한다. 다른 빈 화면에 놓으면 취소된다.
- 배낭이 가득 차서 E 줍기가 막히면 OnPickupBlocked로 교체 팝업을 연다. 칸을 고르면 ReplaceWithDrop, 취소하면 드롭을 두고 닫는다. 지도 중 공격을 막고, 교체·룬 선택 중에는 공격·회피·조사·퀵슬롯을 막는다. 교체 팝업 중 새 룬 선택이 들어오면 교체를 취소하고 룬 선택을 우선한다.
- 조정 위치는 PC_Player의 QuickSlotActions, ReplaceWidgetClass, ReplaceWidgetZOrder, bPauseWhileReplace와 각 아이템 DA의 DisplayName, Description, Icon, QuickSlot, UseAbility다. T022에서 슬롯·버리기 구역·교체 WBP와 IMC_Player를 연결한다.
- 테스트는 T022 예정 경로 Content/RA/Test/013_Backpack/에서 한다. 이번 작업에서 만든 에셋은 없다. T019·T020·T022 통합 후 위 사용자 확인 항목을 수행한다.
- 문서 차이: 완료 기준의 ‘부산물을 밟으면’은 README 6.1과 ALootDropAct의 E 줍기 규칙과 다르다. PIE에서는 배낭을 채우고 드롭 범위에서 E를 누른다. ‘[버리기]만’은 [사용]의 표시 조건이며 헤더 계약대로 선택 중 [주머니 ↔ 배낭]도 보인다. 클래스 구조 변경은 없다.
- 검증: UE 5.8 프로젝트 파일 생성은 쓰기 권한 오류로 미완료다. 원본 경로에서 -NoIntellisense로 재시도해 솔루션을 썼으나 엔진 Intermediate/TargetInfo.json 갱신에서 실패했다. RAEditor Win64 Development 전체 빌드는 선행 검증 실패로 미실시다. 기존 RA 모듈의 Development 컴파일 옵션과 MSVC 14.44로 변경한 .cpp 5개를 개별 컴파일해 모두 성공했다. PIE는 사용자 확인 대기다.
