# T007 UI 위젯 트리·테스트 폴더·문서, PR 1차 검토
- 마일스톤: M1-4 후속 (사용자 결정: UI를 미리 만든 위젯 + 이벤트 갱신으로 전환)
- 담당: Gemini
- 브랜치: `feat-ui-widget-structure` (**T006 완료 커밋이 올라온 뒤** 최신을 받아 그 위에서 작업한다. 새 브랜치를 만들지 않는다)
- 먼저 읽을 것: `AGENTS.md` 3장(에디터 MCP)·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·4장, `Docs/Rules/Architecture.md`의 "UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신" 결정, `Docs/Tasks/T006-ui-widget-refresh-code.md`(완료 보고 포함), 아래 "구조"의 헤더 주석

> **역할 (시범 분담):** Gemini는 **에디터 MCP 에셋(WBP 위젯 트리)·테스트 폴더·문서·PR 1차 검토**를 맡는다. 사용자 요청에 따른 분담이므로 Gemini가 `Architecture.md`를 고친다(AGENTS.md 4장 역할 분담 예외, 사유 = "UI 구조 전환 시범 분담, 사용자 요청". 커밋 본문에 `예외 수정:`과 이 사유를 적는다). **C++ 코드는 고치지 않는다.** 코드 문제를 찾으면 고치지 말고 PR 검토 코멘트와 완료 보고에 적는다.

## 구조 (T006까지 올라온 C++)
- `UDungeonMapWdgt`, `UDungeonMapGridWdgt`, `UBackpackWdgt`, `UTownScreenWdgt`, `UTownStoredMapEntryWdgt`, `UTownDepartEntryWdgt` (`RA/Source/RA/Public/Widget/`). `BindWidget` 이름·종류는 각 헤더가 기준이다.

## 에디터 MCP (먼저 확인)
- 에디터를 열어야 MCP(`http://127.0.0.1:8000/mcp`)가 뜬다. 꺼져 있으면 `RA/RA.uproject`로 연다.
- **먼저 `describe_toolset("UMGToolSet.UMGToolSet")`로 도구를 확인한다.** Claude가 확인했을 때 `CreateWidgetBlueprint`·`AddWidget`·`RenameWidget`·`MoveWidget`·`WrapWidgets`·`ToggleWidgetAsVariable`·`GetWidgets`·`CompileWidgetBlueprint`가 있었다. 위젯·슬롯 속성은 툴셋 설명대로 `ObjectTools.list_properties` → `set_properties` 순서로 바꾼다(속성 이름을 추측하지 않는다).
- `BindWidget` 위젯은 **이름을 헤더와 똑같이** 하고 변수(Is Variable)로 둔다. 하나라도 빠지면 WBP 컴파일이 실패한다(`BindWidgetOptional`은 없어도 된다).
- MCP로 위젯 트리를 만들 수 없으면(도구 실패) 그 WBP는 만들지 말고, 아래 표를 사용자가 에디터 Designer에서 손으로 만들 단계별 목록으로 완료 보고에 적는다.
- `.uasset`을 파일로 직접 편집하지 않는다. **PIE는 실행하지 않는다**(자동 입력 포함). 블루프린트 컴파일과 MCP 조회로 확인할 수 있는 것만 확인한다.
- 커밋하지 않은 다른 파일(`RA/RA.uproject`, `GM_Test_ExpeditionLoop.uasset`, `RA/.antigravity/`, `RA/.claude/`, `RA/.cursor/`, `RA/.mcp.json`, `RA/AGENTS.md` 등)은 건드리지도 커밋하지도 않는다.

## 할 일

### 1. 위젯 블루프린트 (모두 `Content/RA/UI/` 아래)
트리는 `부모 → 자식` 순서다. 굵은 이름이 `BindWidget` 이름이다. 크기·색·여백은 이전 화면과 비슷하면 된다.

| 에셋 | 부모 | 위젯 트리 | 클래스 기본값 |
| :--- | :--- | :--- | :--- |
| `/Game/RA/UI/Map/WBP_Dungeon_MapGrid` (새로) | `UDungeonMapGridWdgt` | 트리 없음(지형은 C++가 그린다) | 기본값 그대로 |
| `/Game/RA/UI/Backpack/WBP_Backpack_Slot` (새로) | `UUserWidget` | SizeBox(64×64) → Border(어두운 색, 테두리 느낌) | — |
| `/Game/RA/UI/Backpack/WBP_Backpack` (새로) | `UBackpackWdgt` | Border(패널 색 0.08,0.07,0.06,0.9, 여백 16) → VerticalBox: TextBlock "탐사 배낭" · WrapBox **`SlotContainer`** · TextBlock "안전 주머니" · HorizontalBox **`SafePouchContainer`** · TextBlock **`PlaceholderText`** "(M2-5에서 아이템이 들어간다)" | `SlotWidgetClass` = `WBP_Backpack_Slot` |
| `/Game/RA/UI/Map/WBP_Dungeon_Map` (기존, 부모 그대로) | `UDungeonMapWdgt` | Border(배경 0,0,0,0.7, 여백 48, 화면 채움) → HorizontalBox: ① VerticalBox(Fill): TextBlock **`TitleText`**(18 굵게) · HorizontalBox[TextBlock **`SummaryText`**(Fill, 11) · TextBlock **`FloorHintText`**(11)] · TextBlock **`ValueText`**(11) · Overlay(Fill)[**`MapGrid`**(`WBP_Dungeon_MapGrid`, 채움) · TextBlock **`NoticeText`**(가운데, 18)] ② Spacer(폭 24) ③ SizeBox(폭 320) → **`Backpack`**(`WBP_Backpack`, 채움) | 기본값 그대로 |
| `/Game/RA/UI/Town/WBP_Town_StoredMapEntry` (새로) | `UTownStoredMapEntryWdgt` | HorizontalBox: TextBlock **`InfoText`**(16, 세로 가운데) · Button **`DepartButton`**(TextBlock "이 지도로 출정") · Button **`SellButton`**(TextBlock "판매") | — |
| `/Game/RA/UI/Town/WBP_Town_DepartEntry` (새로) | `UTownDepartEntryWdgt` | Button **`DepartButton`** → TextBlock **`LabelText`**(16) | — |
| `/Game/RA/UI/Town/WBP_Town_Screen` (기존, 부모 그대로) | `UTownScreenWdgt` | Border(패널 색 0.02,0.02,0.03,0.85, 여백 48, 화면 채움) → ScrollBox → VerticalBox: TextBlock "대장간"(28) · TextBlock **`GoldText`**(16) · VerticalBox **`PendingSection`**(위 여백 16)[TextBlock "이번 탐사 지도" · TextBlock **`PendingText`** · HorizontalBox[Button **`SellPendingButton`**(TextBlock "판매") · Button **`StorePendingButton`**(TextBlock "보관")] · TextBlock **`StorageFullNotice`** "보관함이 가득 찼습니다. 판매만 할 수 있습니다."] · TextBlock "보관 지도"(위 여백 16) · TextBlock **`EmptyStorageNotice`** "보관한 지도가 없습니다." · VerticalBox **`StoredMapList`** · TextBlock "출정"(위 여백 16) · VerticalBox **`DepartList`** | `StoredMapEntryClass` = `WBP_Town_StoredMapEntry`, `DepartEntryClass` = `WBP_Town_DepartEntry` |

- 글자 색은 밝은 색(0.95, 0.92, 0.85), 크기는 괄호 안 숫자. 버튼 글자는 어두운 색이 보이면 된다.
- 모든 WBP를 `CompileWidgetBlueprint`로 컴파일하고 오류가 없음을 확인한 뒤 저장한다.

### 2. 테스트 폴더 `Content/RA/Test/007_UIWidgetRefresh/`
| 에셋 | 만드는 방법 | 설정 |
| :--- | :--- | :--- |
| `GM_Test_UIWidgetRefresh` | 블루프린트, 부모 `ARAGM` | `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`(재사용) |
| `Lvl_Test_UIWidgetRefresh` | `/Game/RA/Test/006_ExpeditionLoop/Lvl_Test_ExpeditionLoop` 복제 | World Settings GameMode Override = `GM_Test_UIWidgetRefresh` |
- 재사용: `PC_Town`, `WBP_*`(본편), 던전 쪽은 `Lvl_OldMine`(출정하면 열린다)과 `Lvl_Test_DungeonFloors`(층 넘겨 보기 확인용). 재사용 에셋은 고치지 않는다.

### 3. 문서
- `Docs/Rules/Architecture.md`
    - "클래스별 역할" 표: `UDungeonMapWdgt` 행을 새 구조로 고치고, `UDungeonMapGridWdgt`·`UBackpackWdgt`·`UTownStoredMapEntryWdgt`·`UTownDepartEntryWdgt` 행을 추가하고, `UTownScreenWdgt` 행을 새 구조로 고친다. `UDungeonDefinitionDA` 행에 `GetDisplayNameSafe`를 더한다. (헤더 주석과 T006 완료 보고 기준)
    - "블루프린트 연결 현황" 표: 위 WBP 7개와 테스트 007 두 에셋을 넣고, `WBP_Dungeon_Map`·`WBP_Town_Screen`의 "기본값(위젯 트리 없음)" 설명을 고친다.
    - 기술 결정과 상속 구조는 Claude가 이미 고쳤다. 다르게 보이면 고치지 말고 보고한다.

### 4. PR 1차 검토
- 이 브랜치의 PR(base `feat-m1-4-expedition-assets`)에 검토 코멘트를 남긴다: T006 코드가 헤더 주석·요청서와 맞는지(특히 매 프레임 텍스트 갱신이 없는지, 구독 해제, 하드코딩), WBP 이름·`BindWidget` 일치, 명명 규칙. 문제는 고치지 않고 적는다.

## 수정 가능한 파일
- 위 표의 WBP 7개(`Content/RA/UI/Map/`, `Content/RA/UI/Backpack/`, `Content/RA/UI/Town/`)
- `Content/RA/Test/007_UIWidgetRefresh/` 아래 새 에셋
- `Docs/Rules/Architecture.md`의 "클래스별 역할"·"블루프린트 연결 현황" 표
- 이 요청서의 "완료 보고" 칸

## 데이터
- 새 데이터 없음.

## 완료 기준
- [ ] WBP 7개가 컴파일 오류 없이 저장되었다 (`BindWidget` 이름 일치)
- [ ] `WBP_Town_Screen`의 `StoredMapEntryClass`·`DepartEntryClass`, `WBP_Backpack`의 `SlotWidgetClass`가 연결되었다
- [ ] 테스트 폴더 `Content/RA/Test/007_UIWidgetRefresh`를 만들었다
- [ ] `Architecture.md` 두 표를 고쳤다
- [ ] PR에 1차 검토 코멘트를 남겼다
- [ ] 아래 사용자 확인 절차를 완료 보고에 적었다 (동작 확인은 사용자 확인 필요)

## 사용자 확인 절차 (완료 보고에 그대로 옮기고, 실제와 다르면 고친다)
1. `Lvl_Test_UIWidgetRefresh`를 Play → 거점 화면: 제목·골드가 보이고 정산 대기 구역은 숨겨져 있으며, "보관한 지도가 없습니다."와 `[옛 광산 새 지도로 출정]`이 보인다.
2. 출정 → 던전에서 Tab → 지도: 왼쪽 위 제목(던전·층·MapSeed), 요약·지도 값어치, 오른쪽 배낭(빈 칸 6개 + 안전 주머니 1칸 + 안내 문구), 가운데 지형.
3. 지도를 연 채 이동 → 플레이어 점이 계속 움직이고(지형 라이브), 새 칸에 들어설 때 요약의 방문 칸 수와 값어치가 바로 바뀐다.
4. 표식 조사(E) → 조사 수·값어치가 바뀐다. 금 간 벽을 부수면 지도에 통로가 생긴다.
5. 계단으로 층 이동 → 지도가 새 층으로 바뀐다. 휠·↑/↓ → 제목의 층이 바뀌고, 안 가 본 층은 가운데에 "아직 내려가 보지 않은 층이다."가 보인다.
6. 1층 입구에서 귀환 → 거점 화면에 정산 대기 내역과 [판매]·[보관]이 보인다. 보관 → 보관 지도 목록에 한 줄 생기고 정산 구역이 사라진다. 판매 → 골드가 바뀐다. 보관 지도로 출정 → 그 지도가 목록에서 빠진다.

## 에디터에서 해야 할 일
- 위 1·2번이 모두 에디터 작업이다. MCP로 할 수 없는 단계만 사용자에게 넘긴다.

## 완료 보고 (수행자가 작성)
- 변경한 파일·에셋:
- MCP 위젯 트리 생성 결과: (도구로 된 것 / 사용자에게 넘긴 단계)
- 동작 설명: (AGENTS.md 6장 "동작 설명")
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과)
- PR 검토 결과:
- 남은 문제:
