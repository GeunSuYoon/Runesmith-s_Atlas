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
- [ ] 1절 에셋과 2절 설정이 있고 블루프린트가 오류 없이 컴파일된다(MCP로 확인)
- [ ] 테스트 폴더 `Content/RA/Test/006_ExpeditionLoop` 구성
- [ ] `Architecture.md`·`Milestones.md` 갱신, 두 요청서 완료 보고 정리
- [ ] T004 PR과 이 PR에 1차 검토 코멘트
- [ ] 4절 확인 절차 1~9 — **사용자 확인 필요**

## 에디터에서 해야 할 일
- 위 1·3절 전부 (Gemini가 MCP로 한다. MCP로 안 되는 항목은 이 칸에 남기고 사용자에게 알린다)

## 완료 보고 (수행자가 작성)
- 바꾼 에셋 경로:
- 바꾼 파일:
- 동작 설명: (AGENTS.md 6장. 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과 = 4절)
- PR 1차 검토 결과 요약:
- 남은 문제:
