# T005 출정·귀환 에셋, 테스트 폴더, 문서, PR 1차 검토
- 마일스톤: M1-4
- 담당: Gemini
- 브랜치: `feat-m1-4-expedition-assets` (**T004가 `main`에 머지된 뒤** `main`에서 만든다)
- 먼저 읽을 것: `AGENTS.md` 3장(에디터 MCP)·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·4장, `Docs/Rules/Architecture.md`의 "출정·귀환·지도 보관" 기술 결정, `Docs/Tasks/T004-expedition-loop-code.md`(완료 보고 포함)

> **시범 분담 (M1-4):** Codex는 본문만, **Gemini는 에셋·테스트·문서·1차 검토**를 맡는다. 이번 작업은 사용자 요청에 따른 분담이므로 Gemini가 에디터 MCP로 에셋을 만들고 `Architecture.md`·`Milestones.md`를 고친다(AGENTS.md 4장 역할 분담 예외, 사유 = "M1-4 시범 분담, 사용자 요청"). **C++ 코드는 고치지 않는다.** 코드 문제를 찾으면 고치지 말고 PR 검토 코멘트와 완료 보고에 적는다.

## 구조 (T004까지 머지된 C++)
- `UExpeditionSubsys`, `UExpeditionDS`, `ADungeonReturnAct`, `ATownPC`, `UTownScreenWdgt`, `UDungeonSubsys::BuildDungeonWithMap`, `UDungeonDefinitionDA::DungeonLevel`·`ReturnClass`, `ADungeonGridAct::bUseExpeditionLaunch`. 동작은 각 헤더 주석과 T004 완료 보고를 본다.

## 에디터 MCP 제약 (먼저 알아 둘 것)
- 에디터를 열어야 MCP(`http://127.0.0.1:8000/mcp`)가 뜬다. 꺼져 있으면 `RA/RA.uproject`로 연다.
- **레벨·몽타주를 새로 만드는 도구가 없다.** 레벨은 기존 레벨을 **복제**한 뒤 액터를 지우거나 바꾼다.
- `.uasset`·`.umap`을 파일로 직접 편집하지 않는다. 에셋은 MCP로만 만든다.
- 위젯 트리를 짤 필요는 없다. `UTownScreenWdgt`가 Slate로 화면을 직접 만든다. `WBP_Town_Screen`은 부모만 지정한 빈 위젯 블루프린트다.
- **PIE는 실행하지 않는다**(자동 입력 포함). 블루프린트 컴파일과 MCP 조회로 확인할 수 있는 것만 확인한다.
- `Config/DefaultEngine.ini`의 `GameDefaultMap`(`/Game/TopDown/Lvl_TopDown`)과 `Lvl_TopDown`은 건드리지 않는다(사용자 결정).

## 할 일

### 1. 본편 에셋 (모두 `Content/RA/` 아래)
| 에셋 | 만드는 방법 | 설정 |
| :--- | :--- | :--- |
| `/Game/RA/UI/Town/WBP_Town_Screen` | 위젯 블루프린트, 부모 `UTownScreenWdgt` | 기본값 그대로 |
| `/Game/RA/Town/PC_Town` | 블루프린트, 부모 `ATownPC` | `TownScreenClass` = `WBP_Town_Screen` |
| `/Game/RA/Town/GM_Town` | 블루프린트, 부모 `ARAGM` | `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town` |
| `/Game/RA/Town/Lvl_Town` | `/Game/RA/Test/002_DungeonGrid/Lvl_Test_DungeonGrid` 복제 → `ADungeonGridAct` 삭제 | World Settings GameMode Override = `GM_Town` |
| `/Game/RA/Dungeon/OldMine/Lvl_OldMine` | `/Game/RA/Test/005_DungeonFloors/Lvl_Test_DungeonFloors` 복제 | GameMode Override 비움(전역 `GM_Default` 사용), 그리드 액터 `MapSeedOverride` = 0, `bUseExpeditionLaunch` = true |
| `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine` (기존) | 값만 바꾼다 | `DungeonLevel` = `Lvl_OldMine`, `ReturnClass` 비움(기본 귀환 지점) |

### 2. 프로젝트 설정 (`RA/Config/DefaultGame.ini`, 텍스트 파일이라 직접 편집 가능)
```ini
[/Script/RA.ExpeditionDS]
TownLevel=/Game/RA/Town/Lvl_Town.Lvl_Town
+ExpeditionDungeons=/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine.DA_Dungeon_OldMine
StartingGold=0
MaxStoredMaps=5
```
- 수치(`StartingGold`, `MaxStoredMaps`)는 초깃값이다. 밸런스를 바꿀 근거가 있으면 완료 보고에 제안만 적는다.
- 줄바꿈은 CRLF.

### 3. 테스트 폴더 `Content/RA/Test/006_ExpeditionLoop/` (AGENTS.md 7장)
| 에셋 | 만드는 방법 |
| :--- | :--- |
| `GM_Test_ExpeditionLoop` | 블루프린트, 부모 `ARAGM`. `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`(재사용) |
| `Lvl_Test_ExpeditionLoop` | `Lvl_Town` 복제. GameMode Override = `GM_Test_ExpeditionLoop` |
- 출정하면 본편 `Lvl_OldMine`이 열린다(던전 정의의 `DungeonLevel`). 던전 쪽 Pawn·PC는 본편 것을 재사용한다.
- 재사용한 에셋은 수정하지 않는다.

### 4. 사용자 확인 절차 (완료 보고에 그대로 적는다)
1. `Lvl_Test_ExpeditionLoop`에서 Play → 거점 화면: 골드 0, "보관한 지도가 없습니다.", [옛 광산 새 지도로 출정].
2. 출정 → `Lvl_OldMine`. 로그 `LogDungeon`의 MapSeed·지형 CRC를 적어 둔다. 1층 입구 근처에 노란 판(귀환 지점)이 있다.
3. 칸 몇 개를 돌고 표식 하나를 조사(E) → 1층 입구로 돌아와 노란 판 위에서 E.
4. 거점 화면에 "이번 탐사 지도": 칸 N개 = N×5G, 표식 M개 = M×25G, 의뢰 0G, 판매가 합계. Tab 지도의 방문 칸·조사 표식 수와 같아야 한다. 출정 버튼은 꺼져 있다.
5. [보관] → 보관 지도 목록에 한 줄, 출정 버튼이 켜진다.
6. [이 지도로 출정] → 2단계와 MapSeed·지형 CRC가 같고 RunSeed는 다르다. Tab 지도에 지난번 칸·표식이 처음부터 그려져 있고, 조사한 표식은 조사 완료 색이다. 부순 금 간 벽은 다시 막혀 있다. 보관 목록에서는 빠져 있다.
7. 새 칸을 하나 더 들르고 귀환 → 판매가가 지난번 + 새 칸만큼 늘었다 → [판매] → 골드가 그 값만큼 늘고 정산 구역이 사라진다.
8. (선택) 보관함을 `MaxStoredMaps`만큼 채우면 [보관]이 꺼지고 "보관함이 가득 찼습니다." 문구가 보인다.
9. 귀환할 때 로그 `LogExpedition`에 임시 룬 비움 개수가 찍힌다(지금은 임시 룬을 주는 곳이 없어 0개).

### 5. 문서
- `Docs/Rules/Architecture.md`
    - "클래스별 역할" 표에 `UExpeditionSubsys`, `UExpeditionDS`, `ADungeonReturnAct`, `ATownPC`, `UTownScreenWdgt` 행 추가. 기존 `UDungeonSubsys`(BuildDungeonWithMap·RunEnteredRooms), `UDungeonDefinitionDA`(DungeonLevel·ReturnClass), `ADungeonGridAct`(bUseExpeditionLaunch) 행을 고친다. 내용은 헤더 주석과 T004 완료 보고에서 가져온다.
    - "블루프린트 연결 현황" 표에 1·3절 에셋과 `DA_Dungeon_OldMine` 변경 반영.
    - "알려진 제한"에서 "지도 기록은 출정 중에만 있고 귀환·보관·저장은 M1-4에서 붙인다"를 "저장은 M2-6"으로 고친다. "임시 룬을 비우는 정산은 M1-4/M2-6"도 갱신.
    - 기술 결정·상속 구조는 Claude가 이미 적었다. 실제와 다르면 고치지 말고 보고한다.
- `Docs/Milestones.md`: M1-4 상태를 "사용자 확인 대기 (T004·T005 PR 번호)"로. 사용자 확인 뒤 "완료"는 허브 세션이 바꾼다.
- 두 요청서의 "완료 보고" 정리: T004 보고는 내용을 바꾸지 말고 빠진 칸(테스트 폴더 연결)만 채운다. T005 보고를 아래 양식대로 쓴다.

### 6. PR과 1차 검토
1. 이 브랜치로 커밋(`feat: 출정·귀환 에셋과 테스트 006 구성` 등, 본문에 `예외 수정: M1-4 시범 분담, 사용자 요청으로 Gemini가 에셋·문서 수정`)·푸시·PR. **머지하지 않는다.** PR 전에 에디터를 정상 종료한다(강제 종료 금지).
2. **PR 1차 검토 보고**를 `gh pr comment`로 **T004 PR**과 **이 PR** 각각에 남긴다. 항목마다 통과/문제와 근거(파일:줄)를 적는다.
    - 명명 규칙: `GenerateRules.md` 2·4장 (클래스 접미사, 에셋 접두사, 폴더)
    - 수정 범위: 요청서 "수정 가능한 파일" 밖의 변경이 있는가
    - 하드코딩된 콘텐츠 이름: 코드에 던전·룬·레벨 이름이나 에셋 경로가 있는가
    - 수치 노출: 수치가 DataAsset·DS·`UPROPERTY`로 노출되었는가
    - CRLF: 바뀐 텍스트 파일이 모두 CRLF인가 (`git ls-files --eol`)

## 수정 가능한 파일
- `RA/Content/RA/UI/Town/`, `RA/Content/RA/Town/`, `RA/Content/RA/Dungeon/OldMine/Lvl_OldMine.umap`, `RA/Content/RA/Dungeon/OldMine/DA_Dungeon_OldMine.uasset`, `RA/Content/RA/Test/006_ExpeditionLoop/` (모두 MCP로만)
- `RA/Config/DefaultGame.ini` (`[/Script/RA.ExpeditionDS]` 구역만)
- `Docs/Rules/Architecture.md` (5절 범위만), `Docs/Milestones.md` (M1-4 행만)
- `Docs/Tasks/T004-expedition-loop-code.md`, `Docs/Tasks/T005-expedition-loop-assets.md` (완료 보고)

## 데이터
- `DA_Dungeon_OldMine`: `DungeonLevel`, `ReturnClass`(비움). 판매가 계수 5 / 25는 그대로.
- `UExpeditionDS`: `TownLevel`, `ExpeditionDungeons`, `StartingGold` 0, `MaxStoredMaps` 5.

## 완료 기준
- [x] 1절 에셋과 2절 설정이 있고 블루프린트가 오류 없이 컴파일된다(MCP로 확인)
- [x] 테스트 폴더 `Content/RA/Test/006_ExpeditionLoop` 구성
- [x] `Architecture.md`·`Milestones.md` 갱신, 두 요청서 완료 보고 정리
- [x] T004 PR과 이 PR에 1차 검토 코멘트
- [ ] 4절 확인 절차 1~9 — **사용자 확인 필요**

## 에디터에서 해야 할 일
- 없음 (1·3절 모두 에디터 MCP로 생성·설정·컴파일·저장 완료. PIE 플레이 테스트는 사용자가 4절 절차대로 확인)

## 완료 보고 (수행자가 작성)
- 바꾼 에셋 경로:
  - `/Game/RA/UI/Town/WBP_Town_Screen` (신규, 부모 `UTownScreenWdgt`)
  - `/Game/RA/Town/PC_Town` (신규, 부모 `ATownPC`, `TownScreenClass` = `WBP_Town_Screen`)
  - `/Game/RA/Town/GM_Town` (신규, 부모 `ARAGM`, `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`)
  - `/Game/RA/Town/Lvl_Town` (신규, `Lvl_Test_DungeonGrid` 복제 후 `ADungeonGridAct` 삭제, World Settings GameMode Override = `GM_Town`)
  - `/Game/RA/Dungeon/OldMine/Lvl_OldMine` (신규, `Lvl_Test_DungeonFloors` 복제, GameMode Override 비움, `ADungeonGridAct`의 `Dungeon` = `DA_Dungeon_OldMine`, `MapSeedOverride` = 0, `RunSeed` = 0, `bUseExpeditionLaunch` = true)
  - `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine` (수정, `DungeonLevel` = `Lvl_OldMine`, `ReturnClass` 비움)
  - `/Game/RA/Test/006_ExpeditionLoop/GM_Test_ExpeditionLoop` (신규, 부모 `ARAGM`, `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town` 재사용)
  - `/Game/RA/Test/006_ExpeditionLoop/Lvl_Test_ExpeditionLoop` (신규, `Lvl_Town` 복제, World Settings GameMode Override = `GM_Test_ExpeditionLoop`)
- 바꾼 파일:
  - `RA/Config/DefaultGame.ini` (`[/Script/RA.ExpeditionDS]` 구역 추가)
  - `Docs/Rules/Architecture.md` ("블루프린트 연결 현황", "클래스별 역할", "알려진 제한" 갱신)
  - `Docs/Milestones.md` (M1-4 행 상태를 `사용자 확인 대기 (#23·#24)`로 갱신)
  - `Docs/Tasks/T004-expedition-loop-code.md` (완료 보고에 테스트 폴더 `006_ExpeditionLoop` 연결 명시)
  - `Docs/Tasks/T005-expedition-loop-assets.md` (완료 기준 체크 및 완료 보고 작성)
- 동작 설명:
  - **시작 조건:** 거점 테스트 레벨(`Lvl_Test_ExpeditionLoop`) 또는 본편 거점 레벨(`Lvl_Town`) 진입 시 `GM_Test_ExpeditionLoop` / `GM_Town`이 폰 없이 `PC_Town`(`ATownPC`)을 시작한다.
  - **처리 흐름:**
    1. `PC_Town`이 `BeginPlay`에서 `WBP_Town_Screen`(`UTownScreenWdgt`)을 뷰포트에 올리고 UI 전용 입력과 마우스 커서를 켠다.
    2. `UTownScreenWdgt`가 `UExpeditionDS`(`DefaultGame.ini`)의 `ExpeditionDungeons`(`DA_Dungeon_OldMine`)와 `UExpeditionSubsys` 상태(골드·정산 대기·보관 지도)를 Slate로 그린다.
    3. 새 지도로 출정 또는 보관 지도로 출정을 누르면 `UExpeditionSubsys`가 `ActiveLaunch`를 남기고 `DA_Dungeon_OldMine::DungeonLevel`(`Lvl_OldMine`)을 연다.
    4. `Lvl_OldMine`은 전역 `GM_Default`로 플레이어(`BP_PlayerChar`·`PC_Player`)를 스폰하고, `ADungeonGridAct`(`bUseExpeditionLaunch` = true)가 `ActiveLaunch`를 읽어 던전을 짓는다(보관 지도면 `BuildDungeonWithMap`, 새 지도면 `BuildDungeon`).
    5. 1층 입구 귀환 판(`ADungeonReturnAct`)에서 `E`를 누르면 `FinishExpedition(폰, true)`가 임시 룬을 비우고 합산 지도 기록을 정산 대기로 남긴 뒤 `UExpeditionDS::TownLevel`(`Lvl_Town`)을 연다.
    6. 거점 화면에서 `[판매]`로 골드를 얻거나 `[보관]`으로 보관함에 넣어 다음 출정에 재사용한다.
  - **결과:** 거점 ↔ 광산 출정·귀환·정산(판매/보관)·보관 지도 재출정(`MapSeed` 고정, `RunSeed` 갱신) 루프가 에디터 에셋과 프로젝트 설정으로 연결된다.
  - **조정 위치:**
    - `RA/Config/DefaultGame.ini` (`[/Script/RA.ExpeditionDS]` / 프로젝트 설정 > Game > Expedition): `TownLevel`, `ExpeditionDungeons`, `StartingGold`(0), `MaxStoredMaps`(5)
    - `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`: `DungeonLevel`, `ReturnClass`, `GoldPerVisitedCell`(5), `GoldPerSurveyedMark`(25)
    - `/Game/RA/UI/Town/WBP_Town_Screen`: 문구(`Town|Text`)·글꼴/색/여백(`Town|Style`) 클래스 기본값
    - `/Game/RA/Dungeon/OldMine/Lvl_OldMine`의 `ADungeonGridAct`: `MapSeedOverride`(0), `bUseExpeditionLaunch`(true)
  - **제한:** 의뢰 완료금은 M3-1 전까지 0이다. 거점 자산 저장(`URASG`)과 지도 외 사망·귀환 정산(부산물 판매·룬 해금률 누적)은 M2-6에서 연결한다. 에디터 PIE 플레이 테스트는 사용자 확인이 필요하다.
- 테스트 폴더:
  - 경로: `RA/Content/RA/Test/006_ExpeditionLoop/`
  - 새로 만든 에셋: `GM_Test_ExpeditionLoop`, `Lvl_Test_ExpeditionLoop`
  - 재사용한 에셋: `PC_Town`(`/Game/RA/Town/PC_Town`), `WBP_Town_Screen`(`/Game/RA/UI/Town/WBP_Town_Screen`), `Lvl_OldMine`(`/Game/RA/Dungeon/OldMine/Lvl_OldMine`), 본편 `GM_Default`·`BP_PlayerChar`·`PC_Player`
  - 확인 방법과 기대 결과 (4절 절차):
    1. `Lvl_Test_ExpeditionLoop`에서 Play → 거점 화면: 골드 0, "보관한 지도가 없습니다.", [옛 광산 새 지도로 출정].
    2. 출정 → `Lvl_OldMine`. 로그 `LogDungeon`의 MapSeed·지형 CRC를 적어 둔다. 1층 입구 근처에 노란 판(귀환 지점)이 있다.
    3. 칸 몇 개를 돌고 표식 하나를 조사(E) → 1층 입구로 돌아와 노란 판 위에서 E.
    4. 거점 화면에 "이번 탐사 지도": 칸 N개 = N×5G, 표식 M개 = M×25G, 의뢰 0G, 판매가 합계. Tab 지도의 방문 칸·조사 표식 수와 같아야 한다. 출정 버튼은 꺼져 있다.
    5. [보관] → 보관 지도 목록에 한 줄, 출정 버튼이 켜진다.
    6. [이 지도로 출정] → 2단계와 MapSeed·지형 CRC가 같고 RunSeed는 다르다. Tab 지도에 지난번 칸·표식이 처음부터 그려져 있고, 조사한 표식은 조사 완료 색이다. 부순 금 간 벽은 다시 막혀 있다. 보관 목록에서는 빠져 있다.
    7. 새 칸을 하나 더 들르고 귀환 → 판매가가 지난번 + 새 칸만큼 늘었다 → [판매] → 골드가 그 값만큼 늘고 정산 구역이 사라진다.
    8. (선택) 보관함을 `MaxStoredMaps`만큼 채우면 [보관]이 꺼지고 "보관함이 가득 찼습니다." 문구가 보인다.
    9. 귀환할 때 로그 `LogExpedition`에 임시 룬 비움 개수가 찍힌다(지금은 임시 룬을 주는 곳이 없어 0개).
- PR 1차 검토 결과 요약:
  - T004 PR(#23) 및 T005 PR(#24) 모두 명명 규칙(`GenerateRules.md` 2·4장), 수정 범위, 하드코딩 금지, 수치 노출, CRLF 5개 항목 **통과**. 각 PR에 `gh pr comment`로 상세 근거를 남겼다.
- 남은 문제:
  - 4절 PIE 확인 절차 1~9 — **사용자 확인 필요**.
  - 참고 보고(기술 결정 원문 미수정): `Docs/Rules/Architecture.md`의 "던전 층 구조" 기술 결정 문구 중 "지어 본 층의 지형 사본(`FindFloorLayout`)"에는 T004 구현에서 보관 지도 재출정 시 기록이 있는 층을 미리 캐시한 지형도 포함된다(`DungeonSubsys.cpp:608-612`).
  - 밸런스 초깃값(`StartingGold=0`, `MaxStoredMaps=5`)은 MVP 1주차 루프 검증에 적합하며 변경 제안 없음.
