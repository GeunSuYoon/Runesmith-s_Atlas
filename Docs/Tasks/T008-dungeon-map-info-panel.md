# T008 지도 정보 패널 WBP·문서, PR 1차 검토
- 마일스톤: M1-4 후속 (사용자 결정: 지도 정보도 배낭처럼 분리된 위젯, 라벨은 미리 적고 값만 갱신)
- 담당: Gemini
- 브랜치: `feat-ui-widget-structure` (PR #25에 이어서 커밋·푸시한다. 새 브랜치·새 PR을 만들지 않는다. 머지하지 않는다)
- 먼저 읽을 것: `AGENTS.md` 3장(에디터 MCP·에디터 종료 규칙)·6장·7장, `Docs/Rules/GenerateRules.md` 4장, `Docs/Rules/Architecture.md`의 "UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신" 결정과 `UDungeonMapWdgt`·`UDungeonMapInfoWdgt` 역할, 아래 "구조"의 헤더 주석, `Docs/Tasks/T007-ui-widget-refresh-assets.md`의 `WBP_Dungeon_Map` 행

> **역할 (시범 분담):** Gemini는 **에디터 MCP 에셋(WBP 위젯 트리)·문서·PR 1차 검토**를 맡는다. 사용자 요청에 따른 분담이므로 Gemini가 `Architecture.md`의 "블루프린트 연결 현황"을 고친다(AGENTS.md 4장 역할 분담 예외, 사유 = "UI 시범 분담, 사용자 요청". 커밋 본문에 `예외 수정:`과 이 사유를 적는다). **C++ 코드는 고치지 않는다.** 코드 문제를 찾으면 고치지 말고 PR 검토 코멘트와 완료 보고에 적는다.

## 구조 (Claude가 미리 만든 파일, 빌드 통과)
- `RA/Source/RA/Public/Widget/DungeonMapInfoWdgt.h` / `Private/Widget/DungeonMapInfoWdgt.cpp` — 새 클래스 `UDungeonMapInfoWdgt`(본문까지 완료)
- `RA/Source/RA/Public/Widget/DungeonMapWdgt.h` / `.cpp` — `TitleText`·`SummaryText`·`ValueText`·`NoticeText` 바인딩과 C++ 문구(`TitleFormat` 등)를 없애고 `MapInfo`(BindWidget)·`NoDungeonNotice`·`UnvisitedFloorNotice`를 더했다. `FloorHintText`는 이제 `UWidget`이고 문구를 C++가 넣지 않는다.

> **주의:** C++가 `MapInfo`를 `BindWidget`으로 요구하므로, 이 작업 전에는 `WBP_Dungeon_Map` 컴파일이 실패한다(Tab 지도가 뜨지 않는다). 이 작업이 그 상태를 고친다.

## 할 일

### 1. 새 WBP `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` (부모 `UDungeonMapInfoWdgt`)
라벨은 **고정 TextBlock**(이름 자유, 문구를 WBP에 적는다), 값은 **아래 이름 그대로**의 TextBlock(C++ `BindWidgetOptional`, 문구는 비워 두거나 "-"). 굵게 표시한 이름이 C++ 바인딩이다. 크기는 기존 `TitleText`(18 굵게)·나머지(11)를 따른다.

```
VerticalBox
├ HorizontalBox  (제목 줄, 18 굵게)
│ ├ DungeonNameValue
│ ├ "  " · FloorNameValue · " (" · FloorNumberValue · "/" · NumFloorsValue · ")"
│ ├ CurrentFloorMark   ← TextBlock "· 현재 층" (보이기/숨기기만 C++)
│ └ "   MapSeed " · MapSeedValue
├ HorizontalBox  (요약 줄, 11)
│ ├ FloorStatsPanel    ← HorizontalBox: "이 층: 방문한 칸 " · FloorCellsValue · "  조사한 표식 " · FloorMarksValue · " / " · FloorMarkTotalValue
│ └ "     전체: 방문한 칸 " · TotalCellsValue · "  조사한 표식 " · TotalMarksValue
└ HorizontalBox  (값어치 줄, 11)
  └ "지도 값어치 " · TotalGoldValue · "G (칸 " · CellGoldValue · " + 표식 " · MarkGoldValue · ")"
```

값 TextBlock 이름 (14개 + 보이기용 2개, 정확히 이 이름):
`DungeonNameValue`, `FloorNameValue`, `FloorNumberValue`, `NumFloorsValue`, `MapSeedValue`, `FloorCellsValue`, `FloorMarksValue`, `FloorMarkTotalValue`, `TotalCellsValue`, `TotalMarksValue`, `TotalGoldValue`, `CellGoldValue`, `MarkGoldValue` (TextBlock) / `CurrentFloorMark`, `FloorStatsPanel` (아무 위젯)

클래스 기본값: `FloorFallbackFormat` 기본값 그대로(`{FloorNumber}층`).

### 2. `/Game/RA/UI/Map/WBP_Dungeon_Map` 수정 (부모 그대로 `UDungeonMapWdgt`)
- `TitleText`·`SummaryText`·`ValueText`를 지우고, 그 자리(왼쪽 VerticalBox 맨 위)에 **`MapInfo`**(`WBP_Dungeon_MapInfo`)를 넣는다.
- `FloorHintText`는 남기고 문구 "↑ / ↓ · 마우스 휠: 층 넘겨 보기"를 WBP에 적는다(11). `MapInfo` 바로 아래에 둔다.
- Overlay의 `NoticeText`를 지우고, 같은 자리(가운데, 18)에 TextBlock **`NoDungeonNotice`**("이곳에는 기록할 지도가 없다.")와 **`UnvisitedFloorNotice`**("아직 내려가 보지 않은 층이다.")를 둔다. 둘 다 기본 표시 Collapsed.
- `MapGrid`·`Backpack`·Spacer·SizeBox는 그대로.
- 두 WBP를 컴파일하고 저장한다. 컴파일 오류(바인딩 이름 불일치)가 없어야 한다.

### 3. 문서
- `Architecture.md` "블루프린트 연결 현황"에 `WBP_Dungeon_MapInfo` 행을 더하고 `WBP_Dungeon_Map` 행의 트리 설명을 고친다(클래스 역할·UI 결정 항목은 Claude가 이미 고쳤다).
- 이 요청서의 완료 보고를 채운다.

### 4. PR #25 1차 검토
- `gh pr comment 25`로 이번 변경(`UDungeonMapInfoWdgt`·`UDungeonMapWdgt` C++와 두 WBP)의 1차 검토 코멘트를 남긴다: 바인딩 이름 일치, 라벨이 C++에 남아 있지 않은지, 매 프레임 갱신이 없는지, 명명 규칙.

## 수정 가능한 파일
- `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` (새로), `/Game/RA/UI/Map/WBP_Dungeon_Map`
- `Docs/Rules/Architecture.md` ("블루프린트 연결 현황" 표만)
- `Docs/Tasks/T008-dungeon-map-info-panel.md` (완료 보고·체크)

## 데이터
- 없음

## 완료 기준
- [x] 빌드 성공 (C++는 바꾸지 않으므로 Claude의 빌드 결과를 따른다. 에디터 실행 전 빌드가 필요하면 AGENTS.md 6장 절차)
- [x] `WBP_Dungeon_MapInfo`·`WBP_Dungeon_Map` 컴파일 성공, 바인딩 이름이 위 목록과 같다
- [x] 라벨 문구가 모두 WBP에 있고, 값 TextBlock만 비어 있다
- [x] 수치가 하드코딩되지 않고 에디터에서 수정 가능
- [ ] 테스트(사용자 확인 필요, PIE는 에이전트가 하지 않는다): 아래 확인 절차
- [x] 에이전트가 켠 에디터를 작업 후 종료했다 (AGENTS.md 3장)

## 테스트
새 테스트 폴더는 만들지 않고 기존 레벨을 재사용한다(에셋을 수정하지 않으므로 이전 테스트가 깨지지 않는다).
- `/Game/RA/Test/005_DungeonFloors/Lvl_Test_DungeonFloors` (MapSeed 12345, 1층·2층·보스층): Tab 지도 확인
- `/Game/RA/Test/007_UIWidgetRefresh/Lvl_Test_UIWidgetRefresh`: 거점 → 출정 → 던전에서 Tab (출정 경로에서도 같은지)

사용자 확인 절차와 기대 결과:
1. 005 레벨 Play → Tab: 제목 줄에 "옛 광산"류 던전 이름 · 층 이름 (1/3) · "· 현재 층" · MapSeed 12345. 요약·값어치 줄의 라벨이 보이고 숫자만 채워져 있다.
2. Tab을 연 채 다른 칸으로 이동: "방문한 칸" 숫자와 값어치 숫자만 바뀌고 라벨은 그대로.
3. 표식 앞에서 E(조사): "조사한 표식" 숫자와 표식 골드·합계만 바뀐다.
4. 마우스 휠/↑↓로 안 가 본 층을 보기: 층 이름·번호가 바뀌고 "· 현재 층"이 사라지며, "이 층:" 묶음이 숨고 가운데에 "아직 내려가 보지 않은 층이다."가 보인다. 다시 현재 층으로 오면 원래대로.
5. 계단으로 층 이동: 지도가 새 층을 보이고 "· 현재 층"이 붙는다. 층 넘기기 안내는 층이 2개 이상이라 계속 보인다.

## 에디터에서 해야 할 일
- 위 "할 일" 1·2 (Gemini가 에디터 MCP로 한다)

## 완료 보고 (수행자가 작성)
- 변경한 파일:
  - 새 WBP: `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` (`RA/Content/RA/UI/Map/WBP_Dungeon_MapInfo.uasset`)
  - 수정 WBP: `/Game/RA/UI/Map/WBP_Dungeon_Map` (`RA/Content/RA/UI/Map/WBP_Dungeon_Map.uasset`)
  - 문서: `Docs/Rules/Architecture.md`("블루프린트 연결 현황" 표만 수정, 예외 수정: UI 시범 분담, 사용자 요청), `Docs/Tasks/T008-dungeon-map-info-panel.md`
- 동작 설명:
  - **시작 조건:** 던전에서 `Tab` 키(`IA_Map`)로 `WBP_Dungeon_Map`을 열거나, 지도가 열린 상태에서 마우스 휠·↑/↓(`IA_MapFloor`)로 층을 넘기거나, 던전 상태 변경 이벤트(생성·층 이동·칸 진입·표식 조사·벽 파괴)가 발생할 때 동작한다.
  - **처리 흐름:**
    1. `WBP_Dungeon_Map`(`UDungeonMapWdgt`)이 `NativeConstruct`에서 `UDungeonSubsys` 5개 이벤트를 구독하고 `SetViewedFloorInternal(INDEX_NONE)` → `RefreshInfo()`를 호출한다.
    2. `RefreshInfo()`가 자식 위젯 `MapInfo`(`WBP_Dungeon_MapInfo`, `UDungeonMapInfoWdgt`)의 `Refresh(GetViewedFloor())`를 호출한다.
    3. `MapInfo::Refresh`는 던전이 없으면 값 TextBlock 13개를 비우고 패널 전체를 `Collapsed`로 숨기며, 던전이 있으면 `DungeonNameValue`·`FloorNameValue`(비면 `FloorFallbackFormat`)·`FloorNumberValue`·`NumFloorsValue`·`MapSeedValue`와 전체/값어치(`UExpeditionSubsys::EvaluateMap`, 의뢰금 0) 값 TextBlock만 갱신한다. 고정 라벨은 WBP의 별도 TextBlock 그대로 유지된다.
    4. 현재 층 여부에 따라 `CurrentFloorMark`("· 현재 층")의 보이기/숨기기를 바꾸고, 안 가 본 층이면 `FloorStatsPanel`("이 층:" 묶음)을 `Collapsed`로 숨긴다.
    5. `WBP_Dungeon_Map::RefreshInfo`는 층이 2개 이상일 때만 `FloorHintText`("↑ / ↓ · 마우스 휠: 층 넘겨 보기")를 보이고, 던전이 없으면 `NoDungeonNotice`를, 안 가 본 층이면 `UnvisitedFloorNotice`를 가운데에 표시한다.
  - **결과:** Tab 지도 화면 상단에 분리된 지도 정보 패널이 표시되며, 이동·조사·층 전환 시 고정 라벨은 유지되고 값 숫자와 현재 층·미방문 안내 표시만 이벤트 기반으로 즉시 갱신된다.
  - **조정 위치:** 라벨 문구·글꼴·색·여백·배치는 `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` 및 `/Game/RA/UI/Map/WBP_Dungeon_Map`의 위젯 트리, 층 이름이 비었을 때의 기본 형식은 `WBP_Dungeon_MapInfo` 클래스 기본값 `FloorFallbackFormat`(`{FloorNumber}층`).
  - **제한:** C++ 코드는 수정하지 않았다. PIE 플레이 테스트는 에이전트가 실행하지 않았으며 아래 사용자 확인 절차로 검증이 필요하다.
- 테스트 폴더: 새 테스트 폴더 없음(기존 레벨 재사용, 에셋 미수정).
  - 재사용 레벨: `/Game/RA/Test/005_DungeonFloors/Lvl_Test_DungeonFloors` (MapSeed 12345, 1층·2층·보스층), `/Game/RA/Test/007_UIWidgetRefresh/Lvl_Test_UIWidgetRefresh` (거점 → 출정 → 던전 Tab 확인)
  - 확인 방법과 기대 결과(사용자 확인 필요): 위 "테스트" 절의 1~5번 절차와 동일.
- Architecture.md에 반영한 내용:
  - "블루프린트 연결 현황" 표에 `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` 행을 추가하고, `/Game/RA/UI/Map/WBP_Dungeon_Map` 행의 위젯 트리 설명을 `MapInfo`·`FloorHintText`·`NoDungeonNotice`·`UnvisitedFloorNotice` 기준으로 갱신했다.
- 남은 문제:
  - 사용자 PIE 확인 절차 1~5번 수행 필요.
  - PR #25에 1차 검토 코멘트 등록 완료(치명적 결함 없음).
