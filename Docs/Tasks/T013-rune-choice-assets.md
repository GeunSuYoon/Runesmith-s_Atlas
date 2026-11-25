# T013 3지선다 에셋: 선택 WBP·룬 성소 BP·후보 풀·발견물 행·테스트 010
- 마일스톤: M2-1
- 담당: Gemini (Neon 모델)
- 브랜치: `feat-rune-choice-assets` (**T011과 T012가 `main`에 머지된 뒤** `main`에서 만든다. 후보 풀이 룬 6종 DA를 가리키기 때문이다)
- 먼저 읽을 것: README.md 2장·5장, `AGENTS.md` 3장·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·1.3·4장, `Docs/Rules/Architecture.md`의 "임시 룬 3지선다" 결정·"UI: … 미리 만든 위젯" 결정·"DataTable 원본은 CSV" 결정, T011 완료 보고, 헤더 `RuneChoiceWdgt.h`·`RuneChoiceEntryWdgt.h`·`RuneShrineAct.h`·`RuneChoicePoolDA.h`·`RAPC.h`

> **역할 (시범 분담):** Gemini는 에디터 MCP 에셋·CSV·테스트 폴더·문서를 맡는다. **C++ 코드는 고치지 않는다.** `Architecture.md`의 "블루프린트 연결 현황" 표는 이 작업 범위로 Gemini가 고친다(커밋 본문에 `예외 수정:`과 사유).

## 구조 (T011까지 올라온 C++)
- `URuneChoiceWdgt`(`BindWidget` `ChoiceContainer`(패널), 선택 `SkipButton`, 기본값 `EntryWidgetClass`)
- `URuneChoiceEntryWdgt`(`BindWidget` `SelectButton`, 선택 `Icon`·`NameText`·`StackText`·`DescriptionText`, 기본값 `StackFormat`)
- `ARuneShrineAct`, `URuneChoicePoolDA`, `UDungeonDefinitionDA::RuneChoicePool`, `ARAPC::RuneChoiceWidgetClass`

## 에디터 MCP
- T007과 같은 방법(`UMGToolSet`)으로 위젯 트리를 만든다. `BindWidget` 이름은 헤더와 똑같이, 변수(Is Variable)로 둔다.
- 다 끝나면 에디터를 정상 종료한다. **PIE는 실행하지 않는다.** 사용자 파일(`RA/.mcp.json` 등)은 건드리지 않는다.

## 할 일

### 1. 위젯 (`Content/RA/UI/Rune/`)
| 에셋 | 부모 | 위젯 트리 | 기본값 |
| :--- | :--- | :--- | :--- |
| `WBP_Rune_ChoiceEntry` | `URuneChoiceEntryWdgt` | SizeBox(폭 260) → Button **`SelectButton`** → VerticalBox: Image **`Icon`**(64×64) · TextBlock **`NameText`**(20 굵게) · TextBlock **`StackText`**(12, 회색) · TextBlock **`DescriptionText`**(13, 줄바꿈) | — |
| `WBP_Rune_Choice` | `URuneChoiceWdgt` | Border(배경 0,0,0,0.6, 화면 채움) → VerticalBox(가운데): TextBlock "임시 룬을 하나 고르세요"(24) · HorizontalBox **`ChoiceContainer`**(항목 사이 여백 16) · Button **`SkipButton`**(TextBlock "건너뛰기") | `EntryWidgetClass` = `WBP_Rune_ChoiceEntry` |
- 문구는 모두 WBP에 적는다. 컴파일하고 저장한다.

### 2. 연결
- `/Game/RA/Player/PC_Player`: `RuneChoiceWidgetClass` = `WBP_Rune_Choice`.
- `/Game/RA/Rune/DA_RuneChoicePool_OldMine`(부모 `URuneChoicePoolDA`): `Entries` = 룬 6종 각 비중 1(파쇄는 시작 룬이라 0.5 — 초안, 근거를 보고), `ChoiceCount` 3, `bExcludeMaxStacked` true, `bCanSkip` true.
- `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`: `RuneChoicePool` = 위 풀.
- `/Game/RA/Rune/Shrine/BP_RuneShrineAct`(부모 `ARuneShrineAct`, 기본 모습 그대로).
- 발견물 테이블: 원본 CSV `Content/RA/Data/01_OldMine/Discovery.csv`(열 `---,ActorClass,Weight`, 행 `RuneShrine`, `ActorClass` = `BP_RuneShrineAct_C` 경로, 비중 1)를 만들고, 기존 빈 `DT_Dungeon_OldMine_Discovery`에 Architecture "DataTable 원본은 CSV"의 "연결" 순서대로 원본을 붙인다(임시 이름으로 가져오기 → 참조 옮기기 → 기존 삭제 → 원래 이름). 발견물 칸 확률은 기존 `GridPreset.csv`의 `DiscoveryCellChance`(0.2 안팎)를 그대로 쓴다.

### 3. 테스트 폴더 `Content/RA/Test/010_RuneChoice/`
| 에셋 | 만드는 방법 | 설정 |
| :--- | :--- | :--- |
| `GM_Test_RuneChoice` | 블루프린트, 부모 `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `Lvl_Test_RuneChoice` | `/Game/RA/Test/002_DungeonGrid/Lvl_Test_DungeonGrid` 복제 | GameMode Override = `GM_Test_RuneChoice`. 입구 칸(그리드 `PreviewDungeon`으로 확인)에 `BP_RuneShrineAct` 2개를 직접 놓는다(던전이 배치하는 성소와 별개로 바로 시험). 미리보기는 지우고 저장한다 |
- 재사용: `BP_PlayerChar`, `PC_Player`, `DA_Dungeon_OldMine`. 재사용 에셋은 위 2번 범위 밖으로 고치지 않는다.

### 4. 문서
- `Docs/Rules/Architecture.md` "블루프린트 연결 현황" 표에 새 에셋과 테스트 010을 넣고 `PC_Player`·`DA_Dungeon_OldMine` 행을 고친다.

## 수정 가능한 파일
- `Content/RA/UI/Rune/` 아래 새 WBP 2개
- `/Game/RA/Rune/DA_RuneChoicePool_OldMine`(새로), `/Game/RA/Rune/Shrine/BP_RuneShrineAct`(새로)
- `/Game/RA/Player/PC_Player`(`RuneChoiceWidgetClass`만), `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`(`RuneChoicePool`만), `DT_Dungeon_OldMine_Discovery`, `Content/RA/Data/01_OldMine/Discovery.csv`(새로)
- `Content/RA/Test/010_RuneChoice/` 아래 새 에셋
- `Docs/Rules/Architecture.md`의 "블루프린트 연결 현황" 표
- 이 요청서의 "완료 보고" 칸

## 데이터
- `DT_Dungeon_OldMine_Discovery` ← `Content/RA/Data/01_OldMine/Discovery.csv` (새로)
- `DA_RuneChoicePool_OldMine` 비중 (초안)

## 완료 기준
- [x] WBP 2개·BP 컴파일 성공, `BindWidget` 누락 없음
- [x] 아래 사용자 확인 절차 작성. 동작 확인 항목은 "사용자 확인 필요"
- [x] 에디터 정상 종료

### 사용자 확인 절차 (PIE는 사용자가 한다)
1. `Lvl_Test_RuneChoice` Play → 입구의 성소에 다가가 E → 게임이 멈추고 룬 3개 카드(이름, "현재 → 다음 / 3", 다음 중첩 설명)가 뜬다. 파쇄는 이미 1중첩이라 "1 → 2 / 3"으로 보인다.
2. 카드를 클릭 → 화면이 닫히고 게임이 다시 움직인다. 출력 로그 `LogRune`에 스택이 바뀐 줄. 그 성소는 회색이 되고 E가 더 안 된다.
3. 두 번째 성소에서 "건너뛰기" → 닫히고, 성소는 그대로라 다시 E로 열 수 있다.
4. 같은 룬을 3중첩까지 고른 뒤 다음 3지선다에는 그 룬이 나오지 않는다.
5. 3지선다가 떠 있는 동안 좌클릭·Space·E가 캐릭터를 움직이지 않는다.
6. 거점에서 `Lvl_OldMine`으로 출정 → 던전 곳곳에 성소(발견물)가 놓인다. 귀환하면 임시 룬이 사라진다(재출정 후 성소 카드의 현재 중첩이 0부터).

## 에디터에서 해야 할 일
- 없음 (MCP로 WBP 2개, 성소 BP, 후보 풀 DA, 발견물 테이블 CSV 연결, `PC_Player`·`DA_Dungeon_OldMine` 연결, 테스트 010 폴더까지 모두 완료). PIE 플레이 테스트만 사용자 확인 필요.

## 완료 보고 (수행자가 작성)
- **변경한 에셋·파일 경로:**
  - 새 WBP 2개: `/Game/RA/UI/Rune/WBP_Rune_ChoiceEntry`, `/Game/RA/UI/Rune/WBP_Rune_Choice`
  - 새 DA·BP: `/Game/RA/Rune/DA_RuneChoicePool_OldMine`, `/Game/RA/Rune/Shrine/BP_RuneShrineAct`
  - 수정 에셋: `/Game/RA/Player/PC_Player`(`RuneChoiceWidgetClass`), `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`(`RuneChoicePool`, `DiscoveryTable`), `/Game/RA/Dungeon/OldMine/DT_Dungeon_OldMine_Discovery`(CSV 원본 연결 및 `RuneShrine` 행 추가)
  - 새 CSV 원본: `RA/Content/RA/Data/01_OldMine/Discovery.csv`
  - 새 테스트 에셋: `/Game/RA/Test/010_RuneChoice/GM_Test_RuneChoice`, `/Game/RA/Test/010_RuneChoice/Lvl_Test_RuneChoice`
  - 문서: `Docs/Rules/Architecture.md`("블루프린트 연결 현황" 표, 예외 수정: T013 3지선다 에셋 시범 분담), `Docs/Tasks/T013-rune-choice-assets.md`
- **데이터 초안 근거 (`DA_RuneChoicePool_OldMine`):**
  - 파쇄(`DA_Rune_Break`) 비중 `0.5`, 나머지 5종(`DA_Rune_Guard`·`DA_Rune_Fire`·`DA_Rune_Gust`·`DA_Rune_Lightning`·`DA_Rune_Vampire`) 각 `1.0`. 파쇄는 플레이어 시작 장착 룬(이미 1중첩 보유)이므로 새 임시 룬 탐색 다양성을 높이면서도 2·3중첩 공명 강화 경로를 남기기 위해 절반 비중(0.5)으로 두었다.
  - `Discovery.csv`의 `RuneShrine` 비중 `1.0`(단일 발견물 행). 칸당 발견물 생성 확률은 기존 `GridPreset.csv`의 `DiscoveryCellChance`를 그대로 사용한다.
- **동작 설명:**
  - **시작 조건:** 플레이어가 입구에 배치된 `BP_RuneShrineAct`(또는 던전 `DiscoveryTable`로 `RunSeed`가 배치한 성소)에 다가가 조사 키 `E`를 누른다.
  - **처리 흐름:**
    1. `ARAPC`가 겹친 `ARuneShrineAct`(`IInteractIntf`)의 `Interact`를 호출한다.
    2. `ARuneShrineAct`가 `OverridePool`(비어 있으면 `DA_Dungeon_OldMine.RuneChoicePool` = `DA_RuneChoicePool_OldMine`)을 읽어 `URuneChoiceSubsys::RequestRuneChoice`를 호출한다.
    3. `URuneChoiceSubsys`가 `RunSeed` 난수열로 최대 중첩 룬을 제외한 3종을 가중 비복원 추첨해 `OnRuneChoiceRequested`를 발행한다.
    4. `ARAPC`가 `WBP_Rune_Choice`를 띄우고 `SetRequest`로 `ChoiceContainer`에 `WBP_Rune_ChoiceEntry` 카드 3개를 채운 뒤 게임을 일시정지한다(`bPauseWhileRuneChoice`).
    5. 카드를 클릭하면 `URuneChoiceEntryWdgt`가 `ConfirmRuneChoice`를 호출해 `URuneCombatComp::AddRunTempRune`으로 임시 룬을 더하고, 성소는 사용 상태(회색, 재사용 불가)가 된다. "건너뛰기"를 누르면 `SkipRuneChoice`로 닫히며 성소는 미사용 상태로 남는다.
  - **결과:** 화면에 반투명 배경 위의 임시 룬 3지선다 카드(아이콘·이름·`현재 → 다음 / 3`·다음 중첩 설명)가 표시되고, 선택 시 임시 룬 중첩이 증가하며 성소 색이 회색으로 바뀐다. 선택/건너뛰기 후 일시정지가 풀리고 게임 입력으로 돌아간다.
  - **조정 위치:**
    - UI 배치·글꼴·문구: `/Game/RA/UI/Rune/WBP_Rune_Choice`, `/Game/RA/UI/Rune/WBP_Rune_ChoiceEntry`(`StackFormat`, `EntryWidgetClass`)
    - 후보 풀·비중·후보 수·건너뛰기: `/Game/RA/Rune/DA_RuneChoicePool_OldMine`(`Entries`, `ChoiceCount`, `bExcludeMaxStacked`, `bCanSkip`)
    - 던전 연결·발견물 행: `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`(`RuneChoicePool`, `DiscoveryTable`), `RA/Content/RA/Data/01_OldMine/Discovery.csv` → `DT_Dungeon_OldMine_Discovery` Reimport
    - 성소 연출·색·개별 풀: `/Game/RA/Rune/Shrine/BP_RuneShrineAct`(`OverridePool`, `ReadyColor`, `UsedColor`)
    - 위젯 클래스·일시정지·Z순서: `/Game/RA/Player/PC_Player`(`RuneChoiceWidgetClass`, `RuneChoiceWidgetZOrder`, `bPauseWhileRuneChoice`)
  - **제한:** PIE 플레이 테스트는 에이전트가 실행하지 않았으며 아래 사용자 확인 절차로 검증이 필요하다. 무기 소켓 수 제한은 M2-2, 전투 보상 호출은 M2-4 범위다.
- **테스트 폴더:**
  - 경로: `/Game/RA/Test/010_RuneChoice/`
  - 새로 만든 에셋: `GM_Test_RuneChoice`(부모 `ARAGM`, `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`), `Lvl_Test_RuneChoice`(`Lvl_Test_DungeonGrid` 복제, GameMode Override = `GM_Test_RuneChoice`, 입구 칸 원점 기준 `(300, -250, 100)`·`(300, 250, 100)`에 `BP_RuneShrineAct` 2개 직접 배치)
  - 재사용한 에셋: `/Game/RA/Player/BP_PlayerChar`, `/Game/RA/Player/PC_Player`, `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine` (요청서 2번 연결 범위 외 미수정)
  - 확인 방법과 기대 결과 (사용자 확인 필요): 위 "사용자 확인 절차" 1~6번과 동일.
- **Architecture.md에 반영한 내용:**
  - "블루프린트 연결 현황" 표에 `WBP_Rune_ChoiceEntry`, `WBP_Rune_Choice`, `DA_RuneChoicePool_OldMine`, `BP_RuneShrineAct`, `GM_Test_RuneChoice`, `Lvl_Test_RuneChoice` 행을 추가하고, `PC_Player`(`RuneChoiceWidgetClass`)와 `DA_Dungeon_OldMine`(`DiscoveryTable`·`RuneChoicePool`) 행을 갱신했다. (예외 수정: T013 3지선다 에셋 시범 분담)
- **남은 문제:** 사용자 PIE 확인 절차 1~6번 수행 필요.
