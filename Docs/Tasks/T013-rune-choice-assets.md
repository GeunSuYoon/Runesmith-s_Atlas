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
- [ ] WBP 2개·BP 컴파일 성공, `BindWidget` 누락 없음
- [ ] 아래 사용자 확인 절차 작성. 동작 확인 항목은 "사용자 확인 필요"
- [ ] 에디터 정상 종료

### 사용자 확인 절차 (PIE는 사용자가 한다)
1. `Lvl_Test_RuneChoice` Play → 입구의 성소에 다가가 E → 게임이 멈추고 룬 3개 카드(이름, "현재 → 다음 / 3", 다음 중첩 설명)가 뜬다. 파쇄는 이미 1중첩이라 "1 → 2 / 3"으로 보인다.
2. 카드를 클릭 → 화면이 닫히고 게임이 다시 움직인다. 출력 로그 `LogRune`에 스택이 바뀐 줄. 그 성소는 회색이 되고 E가 더 안 된다.
3. 두 번째 성소에서 "건너뛰기" → 닫히고, 성소는 그대로라 다시 E로 열 수 있다.
4. 같은 룬을 3중첩까지 고른 뒤 다음 3지선다에는 그 룬이 나오지 않는다.
5. 3지선다가 떠 있는 동안 좌클릭·Space·E가 캐릭터를 움직이지 않는다.
6. 거점에서 `Lvl_OldMine`으로 출정 → 던전 곳곳에 성소(발견물)가 놓인다. 귀환하면 임시 룬이 사라진다(재출정 후 성소 카드의 현재 중첩이 0부터).

## 에디터에서 해야 할 일
- MCP로 만들지 못한 항목만 단계 목록으로 완료 보고에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 에셋 경로:
- 동작 설명: (AGENTS.md 6장 "동작 설명")
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과)
- Architecture.md에 반영한 내용:
- 남은 문제:
