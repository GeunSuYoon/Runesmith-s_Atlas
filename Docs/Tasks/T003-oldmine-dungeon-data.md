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
- [ ] 두 CSV의 열 이름이 행 구조체 프로퍼티 이름과 정확히 같다 (에디터 DataTable 가져오기로 바로 들어갈 수 있다)
- [ ] 모든 행이 위 "지킬 조건"을 만족한다
- [ ] 필수 표식은 `BoundaryStone` 하나다
- [ ] 판매가 계수와 예상 판매가 범위, 각 수치의 근거가 완료 보고에 있다
- [ ] 줄바꿈 CRLF

## 에디터에서 해야 할 일
- (Claude) CSV를 `DT_Dungeon_OldMine_GridPreset`·`DT_Dungeon_OldMine_Mark`에 가져오고, 판매가 계수를 `DA_Dungeon_OldMine`에 넣은 뒤 `Content/RA/Test/002_DungeonGrid`에서 지형이 나오는지 확인한다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 수치와 근거:
- 예상 지도 판매가 범위:
- 남은 문제:
