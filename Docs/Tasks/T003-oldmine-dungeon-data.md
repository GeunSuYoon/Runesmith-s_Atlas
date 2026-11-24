# T003 옛 광산 격자 프리셋·표식·판매가 초깃값 CSV
- 마일스톤: M1-G
- 담당: Gemini
- 브랜치: docs-oldmine-dungeon-data
- 먼저 읽을 것: README.md 1장 "이중 시드", 2장, 7.2·7.3, 8.1 / Docs/Rules/Architecture.md "던전 격자 배치" 결정과 `UDungeonDefinitionDA`·`UDungeonSubsys` 행 / `RA/Source/RA/Public/Data/DungeonDefinitionDA.h`(행 구조체의 주석이 각 열의 뜻이다)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/DungeonDefinitionDA.h` — `FDungeonGridPresetRow`, `FDungeonMarkRow`, `FDungeonSpawnRow`, `UDungeonDefinitionDA`
- 에셋(현재 임시값): `RA/Content/RA/Dungeon/OldMine/DA_Dungeon_OldMine`, `DT_Dungeon_OldMine_GridPreset`(행 `Default` 1개), `DT_Dungeon_OldMine_Mark`(행 `BoundaryStone`·`OldMinecart`·`CollapsedShaft`)

## 할 일
옛 광산의 격자 생성 수치와 표식 목록, 지도 판매가 계수의 **초깃값 CSV 초안**을 만든다. 코드와 `.uasset`은 고치지 않는다. 에셋에 넣는 일은 Claude가 한다.

1. **`GridPreset.csv`** — 열은 `FDungeonGridPresetRow`의 프로퍼티 이름 그대로 쓴다. 첫 열은 행 이름(`---` 또는 `Name`).
   - 2~3개 행. 예: 굽은 갱도가 긴 형태(`WindingChance` 높음), 가지가 많은 형태, 고리가 있는 형태. `Weight`로 나오는 비율을 정한다.
   - `GridSize`는 6×6 고정(README 7.2). `FIntPoint` 열은 `(X=6,Y=6)` 형식.
   - 지킬 조건: `MinActiveCells` ≤ `MaxActiveCells` ≤ 36, `RequiredMinDistance`는 활성 칸 수로 닿을 수 있는 거리, `MinCrackedWallDetour` ≥ 2. 탐사 1회 5~8분(README 앞머리)에 맞춰 칸 수를 고른다. `CellSize`(현재 1600cm)는 던전 정의의 값이라 이 표에 없다 — 칸 수 근거에 함께 적는다.
   - 적 관련 열(`EnemyCellChance`, `MinEnemiesPerCell`, `MaxEnemiesPerCell`, `DiscoveryCellChance`)도 초깃값을 넣는다. 적 클래스는 M2-4에서 생긴다.
2. **`Mark.csv`** — 열은 `FDungeonMarkRow` 이름 그대로(`DisplayName`, `MapIcon`, `ActorClass`, `bRequired`, `Weight`). `MapIcon`·`ActorClass`는 비운다(`None`).
   - 필수 표식은 `BoundaryStone`(경계석) 하나만 `bRequired=True`로 둔다(첫 의뢰, README 7.3).
   - 선택 표식 4~6종을 옛 광산 분위기(README 7.1.1, 7.2)에 맞춰 짓는다. 행 이름은 PascalCase 영문, `DisplayName`은 한국어.
3. **판매가 계수** — `UDungeonDefinitionDA`의 `GoldPerVisitedCell`, `GoldPerSurveyedMark`와 프리셋의 `OptionalMarkCount`를 README 7.3 공식 기준으로 제안한다. 한 판에서 예상되는 방문 칸 수·표식 수로 계산한 **예상 지도 판매가 범위**를 함께 적는다. (의뢰 완료금은 이 작업 범위 밖)

## 수정 가능한 파일
- `Docs/Data/OldMine/GridPreset.csv` (새로 만든다)
- `Docs/Data/OldMine/Mark.csv` (새로 만든다)
- `Docs/Tasks/T003-oldmine-dungeon-data.md`의 "완료 보고" 칸

## 데이터
- `DT_Dungeon_OldMine_GridPreset` ← `GridPreset.csv` (`FDungeonGridPresetRow`)
- `DT_Dungeon_OldMine_Mark` ← `Mark.csv` (`FDungeonMarkRow`)
- `DA_Dungeon_OldMine`: `GoldPerVisitedCell`, `GoldPerSurveyedMark` (보고서에 값만 적는다)

## 완료 기준
- [x] 두 CSV의 열 이름이 행 구조체 프로퍼티 이름과 정확히 같다 (에디터 DataTable 가져오기로 바로 들어갈 수 있다)
- [x] 모든 행이 위 "지킬 조건"을 만족한다
- [x] 필수 표식은 `BoundaryStone` 하나다
- [x] 판매가 계수와 예상 판매가 범위, 각 수치의 근거가 완료 보고에 있다
- [x] 줄바꿈 CRLF

## 에디터에서 해야 할 일
- [x] (Claude) CSV를 `DT_Dungeon_OldMine_GridPreset`·`DT_Dungeon_OldMine_Mark`에 가져오고, 판매가 계수를 `DA_Dungeon_OldMine`에 넣은 뒤 `Content/RA/Test/002_DungeonGrid`에서 지형이 나오는지 확인한다. (에셋 반영 완료. Play 확인은 사용자가 한다 — 아래 "Claude 반영 결과")

## 완료 보고 (수행자가 작성)
- 변경한 파일:
  - `Docs/Data/OldMine/GridPreset.csv` (신규)
  - `Docs/Data/OldMine/Mark.csv` (신규)
  - `Docs/Tasks/T003-oldmine-dungeon-data.md` (완료 기준·완료 보고 작성)
- 테스트 없음: CSV 초안 및 수치 제안 작업으로 코드·에셋 변경 없음.
- 수치와 근거:
  - **공통 칸 수·시간 근거 (`CellSize = 1600cm`, `GridSize = (6,6)`):** 기본 이동 속도 600cm/s 기준 1칸 통과 2.7~3.5초. 활성 칸 18~26칸(평균 ~22칸)에서 65~85% 방문·귀환 시 이동 1.5~2분 + 전투 8~10회(2.2~3.5분) + 표식 조사·룬 선택·배낭 정리(1~1.5분) + 보스전(1~1.5분)으로 README 목표인 **탐사 1회 5~8분**에 맞춘다. 30칸 이상이면 6×6 격자가 꽉 차 우회 지름길 후보가 줄어들므로 상한을 26칸으로 제한했다.
  - **`GridPreset.csv` (3행, 비중 합 10.0 = 50% / 30% / 20%):**
    - `WindingShaft` (`Weight=5.0`, 50%): README 7.2 "굽은 갱도 사이에 벌레가 모이는 채굴실"의 기본형. `EntranceCoord=(0,0)` 모서리 출발, `Min/MaxActiveCells=20~26`, `WindingChance=0.78`, `LoopPassageChance=0.06`으로 긴 굽은 갱도를 만들고 `CrackedWallCount=2`·`MinCrackedWallDetour=5`로 지름길 가치를 높였다. `RequiredMinDistance=6`, `ChamberChance=0.35`, `OptionalMarkCount=3`, `EnemyCellChance=0.50`·`1~3`마리, `DiscoveryCellChance=0.20`.
    - `BranchingTunnels` (`Weight=3.0`, 30%): 갈림길 선택(README 1장 판단 2번)을 강조한 분기형. `EntranceCoord=(0,2)` 남쪽 중앙 출발로 다중 분기를 유도하고, `Min/MaxActiveCells=19~25`, `WindingChance=0.30`, `LoopPassageChance=0.08`, `CrackedWallCount=2`·`MinCrackedWallDetour=4`(가지 간 지름길), `RequiredMinDistance=4`(분기형 최대 거리 고려), `ChamberChance=0.30`. 갈래 탐사 보상으로 `OptionalMarkCount=4`, `DiscoveryCellChance=0.22`를 소폭 상향했다. `EnemyCellChance=0.50`·`1~3`마리.
    - `LoopedChambers` (`Weight=2.0`, 20%): 고리 통로와 채굴실 중심 전투형. `EntranceCoord=(0,0)`, `Min/MaxActiveCells=18~24`(전투 밀도 상승분만큼 칸 수 축소), `WindingChance=0.55`, `LoopPassageChance=0.22`, `CrackedWallCount=1`·`MinCrackedWallDetour=3`(고리로 우회 거리가 줄어드는 점 반영, ≥ 2 충족), `RequiredMinDistance=4`, `ChamberChance=0.45`(수호 룬 `OnRoomEnter` 활용도 강화), `OptionalMarkCount=3`, `EnemyCellChance=0.55`·`1~3`마리, `DiscoveryCellChance=0.20`.
  - **`Mark.csv` (필수 1종 + 선택 5종, `MapIcon=None`, `ActorClass=None`):**
    - `BoundaryStone`("경계석", `bRequired=True`, `Weight=0.0`): README 7.3 1번 의뢰 유일 필수 표식.
    - `OldMinecart`("버려진 광차", `Weight=2.0`) · `CollapsedShaft`("무너진 수갱", `Weight=2.0`): 기존 임시 에셋 행 이름 계승, 옛 광산의 흔한 갱도 표식.
    - `ExposedOreVein`("드러난 광맥", `Weight=1.5`): 채굴실·광석 딱정벌레 테마와 연결되는 자원 표식.
    - `SpiderNestSign`("거미줄 둥지 터", `Weight=1.5`): 광산 거미 계열 적과 보스 구역 분위기 연결.
    - `PilgrimRelief`("옛 순례자 부조", `Weight=1.0`): README 1장 "광산 아래 발견된 옛 순례길" 세계관과 추가 목표(지하 회랑) 복선용 희귀 표식.
  - **`DA_Dungeon_OldMine` 지도 판매가 계수 (의뢰 완료금 제외):**
    - `GoldPerVisitedCell = 5` (기존 임시값 유지): 입구 근처 몇 칸만 밟고 조기 귀환하는 꼼수 수익을 낮게 억제한다.
    - `GoldPerSurveyedMark = 25` (기존 임시값 20 → 25 상향): 표식 1개 조사 가치 = 일반 칸 5칸 방문 가치(1:5). 완전 답사 시 방문 칸 수익(90~130G)과 표식 수익(100~125G)이 약 1:1 균형을 이루어, 길 개척과 표식 조사가 모두 의미 있는 수입원이 된다.
- 예상 지도 판매가 범위 (공식: `방문 칸 × 5 + 조사 표식 × 25`, 의뢰 완료금 제외):
  - **조기 귀환 (6~8칸 방문, 표식 0~1개):** `30 ~ 65G`
  - **표준 탐사 (13~18칸 방문, 경계석 포함 표식 2~3개):** `115 ~ 165G`
  - **완전 답사 (모든 칸·모든 표식 기록):**
    - `WindingShaft` (20~26칸, 총 4표식): `200 ~ 230G`
    - `BranchingTunnels` (19~25칸, 총 5표식): `220 ~ 250G`
    - `LoopedChambers` (18~24칸, 총 4표식): `190 ~ 220G`
  - **요약:** 한 판 기준 약 **115 ~ 250G** (조기 귀환 시 30~65G). 향후 M2-G 경제 테이블(물약·조명탄·귀환 부적·재료·제작비) 설계 시 이 범위를 기준 앵커로 사용한다.
- 남은 문제:
  - `UDungeonSubsys::GenerateLayout`(`RA/Source/RA/Private/Subsystem/DungeonSubsys.cpp:399-409`)에서 선택 표식을 뽑을 때 `PickWeightedRow`가 매번 전체 선택 표식 풀에서 복원 추출한다. 현재 선택 표식을 5종으로 늘려 중복 빈도를 줄였지만, 한 지형에 같은 이름의 선택 표식이 2개 놓일 수 있다. 표식 이름이 지도에서 겹치지 않아야 한다면 추후 비복원 추출로 보완할지 검토가 필요하다.
  - 적·발견물 테이블(`EnemyTable`, `DiscoveryTable`)과 `Mark.csv`의 `MapIcon`·`ActorClass`는 M1-3·M2-4 이후 채워야 한다.
  - `GoldPerVisitedCell`·`GoldPerSurveyedMark`는 M2-G(경제 루프·제작식·상점가 초안) 작성 시 부산물 자동 판매금과 합산해 최종 밸런스를 재검증할 예정이다.

### Claude 반영 결과 (2026-11-24)
- 방법: 에디터 MCP `DataTableTools`의 행 단위 편집(`add_rows` → `set_rows` → `remove_rows`). `import_file`은 새 에셋을 만드는 도구라서, `DA_Dungeon_OldMine`의 참조를 유지하려고 기존 에셋에 행을 직접 넣었다. 값은 CSV와 같다.
- 바꾼 에셋:
  - `/Game/RA/Dungeon/OldMine/DT_Dungeon_OldMine_GridPreset` — 임시 행 `Default` 삭제, `WindingShaft`·`BranchingTunnels`·`LoopedChambers` 3행 추가
  - `/Game/RA/Dungeon/OldMine/DT_Dungeon_OldMine_Mark` — 기존 3행 값 갱신(`OldMinecart`·`CollapsedShaft` 비중 1 → 2, `CollapsedShaft` 이름 "무너진 수직갱" → "무너진 수갱"), `ExposedOreVein`·`SpiderNestSign`·`PilgrimRelief` 3행 추가
  - `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine` — `GoldPerVisitedCell` 5(유지), `GoldPerSurveyedMark` 20 → 25
- 다시 읽어 확인한 값(MCP `get_rows`·`get_properties`):
  - 프리셋 3행, `WindingShaft.WindingChance` 0.78, `BranchingTunnels.EntranceCoord` (0,2), `LoopedChambers.CrackedWallCount` 1 등 전 열이 CSV와 일치
  - 표식 6행, `BoundaryStone.bRequired` True(나머지 False), 한글 `DisplayName` 6개 모두 정상(경계석, 버려진 광차, 무너진 수갱, 드러난 광맥, 거미줄 둥지 터, 옛 순례자 부조)
  - `DA_Dungeon_OldMine`: `GoldPerVisitedCell` 5, `GoldPerSurveyedMark` 25, `GridPresetTable`·`MarkTable` 참조 유지
- CSV 두 개를 작업 폴더에서 CRLF로 맞췄다(저장소에는 `.gitattributes`에 따라 LF로 저장된다).
- 빌드: 코드 변경 없음(프로젝트 파일 재생성·빌드 미실시).
- 테스트: 새 테스트 폴더 없음 — 데이터 수치만 바꾼 작업. 기존 `Content/RA/Test/002_DungeonGrid/Lvl_Test_DungeonGrid`에서 사용자가 Play로 확인한다. `LogDungeon`에 고른 프리셋 이름과 지형 그림이 찍히고, 선택 표식 이름이 새 목록(OldMinecart·CollapsedShaft·ExposedOreVein·SpiderNestSign·PilgrimRelief)에서 나오면 된다.
- 남은 문제: 선택 표식 복원 추출(같은 표식 중복 가능)은 M1-3에서 고친다.
- 추가(사용자 요청): CSV 원본을 `Docs/Data/OldMine/`에서 `RA/Content/RA/Data/01_OldMine/`으로 옮기고, 두 DataTable의 원본 경로를 새 위치로 다시 연결했다. 이후 수치는 CSV에서 고치고 Reimport로 반영한다. (규칙: `GenerateRules.md` 1.3, `Architecture.md` "DataTable 원본은 CSV")