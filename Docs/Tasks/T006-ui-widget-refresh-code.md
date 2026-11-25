# T006 UI 위젯 구조 전환: 함수 본문 구현
- 마일스톤: M1-4 후속 (사용자 결정: UI를 미리 만든 위젯 + 이벤트 갱신으로 전환)
- 담당: Codex
- 브랜치: `feat-ui-widget-structure` (이미 있다. 최신을 받아 그 위에서 작업한다. 새 브랜치를 만들지 않는다)
- 먼저 읽을 것: `AGENTS.md` 3장·6장, `Docs/Rules/Architecture.md`의 "UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신" 결정, 아래 "구조"의 헤더 주석 전체

> **역할 (시범 분담):** Codex는 **선언된 함수의 본문과 빌드 검증만** 한다. 헤더(선언·`UPROPERTY`·시그니처)는 바꾸지 않는다. 에디터 에셋·WBP 위젯 트리·테스트 폴더·`Architecture.md`는 T007(Gemini)이 한다. 선언을 바꿔야 하면 고치지 말고 완료 보고에 적는다.

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Widget/DungeonMapGridWdgt.h` — 지형만 `NativePaint`로 그리는 위젯 (새 클래스)
- `RA/Source/RA/Public/Widget/DungeonMapWdgt.h` — Tab 지도 바깥 정보(`BindWidget` 텍스트) + 이벤트 갱신 (다시 씀)
- `RA/Source/RA/Public/Widget/BackpackWdgt.h` — 탐사 배낭 칸 컨테이너 (새 클래스)
- `RA/Source/RA/Public/Widget/TownScreenWdgt.h` — 거점 화면 (Slate 직접 구성 → `BindWidget` 위젯 트리로 다시 씀)
- `RA/Source/RA/Public/Widget/TownStoredMapEntryWdgt.h` — 보관 지도 한 장 항목 (새 클래스)
- `RA/Source/RA/Public/Widget/TownDepartEntryWdgt.h` — 새 지도로 출정 항목 (새 클래스)
- `RA/Source/RA/Public/Data/DungeonDefinitionDA.h` — `static FText GetDisplayNameSafe(const TSoftObjectPtr<UDungeonDefinitionDA>&)` 추가
- 위 클래스의 `.cpp`는 빈 본문(`// TODO(T006)`)으로 빌드가 통과하는 상태다. 동작 계약은 헤더 주석이 기준이다.

## 할 일

이전 구현은 `git show f990fa9:RA/Source/RA/Private/Widget/DungeonMapWdgt.cpp`, `git show f990fa9:RA/Source/RA/Private/Widget/TownScreenWdgt.cpp`에 있다. 계산·문구 인자는 그대로 옮기고, 그리는 방식만 바꾼다.

### 1. `UDungeonMapGridWdgt` (지형)
- `SetViewedFloor`: 값을 저장만 한다. `ResolveViewedFloor`: `INDEX_NONE`이면 `GetCurrentFloor()`, 아니면 `0 ~ GetNumFloors()-1`로 자른 값.
- `GetMarkIconBrush`: 이전 `UDungeonMapWdgt::GetMarkIconBrush`를 그대로 옮긴다.
- `NativePaint`: 이전 `NativePaint`에서 **격자 부분만** 옮긴다(통로·금 간 벽·칸·현재 칸 강조·표식 기호와 이름·플레이어 점). 다음은 옮기지 않는다: 배경, 배낭 자리, 제목, 층 안내, 요약·값어치, "던전 없음"·"안 가 본 층" 글자(바깥 위젯 몫).
    - 격자 영역 = 이 위젯 크기에서 `GridPadding`을 뺀 영역. `HeaderHeight`·`BackpackPanelWidth` 계산은 없앤다.
    - 던전이 없거나 그 층의 `FindFloorLayout`·`FindFloorRecord`가 없으면 `Super` 결과만 돌려준다.
    - 표식 이름은 `LabelFontSize`·`LabelColor`로 그린다.

### 2. `UDungeonMapWdgt` (Tab 지도 바깥 정보)
- `NativeConstruct`: `SetVisibility(HitTestInvisible)` → `UDungeonSubsys`의 `OnDungeonBuilt`·`OnFloorChanged`·`OnCellEntered`·`OnEdgeChanged`·`OnMarkSurveyed`에 `AddUniqueDynamic` → `SetViewedFloorInternal(INDEX_NONE)` → `RefreshInfo`.
- `NativeDestruct`: 다섯 개 모두 `RemoveDynamic`. (`ARAPC`가 Tab마다 `AddToViewport`/`RemoveFromParent`하므로 떠 있는 동안만 구독된다)
- `GetViewedFloor`: 이전 구현과 같다. `ShiftViewedFloor`: 던전이 있으면 `SetViewedFloorInternal(Clamp(GetViewedFloor()+Delta))` → `RefreshInfo`.
- `SetViewedFloorInternal`: `ViewedFloor` 저장 후 `MapGrid->SetViewedFloor`(같은 값).
- `HandleDungeonBuilt`·`HandleFloorChanged`: `SetViewedFloorInternal(INDEX_NONE)` → `RefreshInfo`. 나머지 세 핸들러: `RefreshInfo`.
- `RefreshInfo`: 헤더 주석의 규칙대로 채운다. 모든 문구는 `FFormatNamedArguments`로 만든다(이름은 헤더 주석). MapSeed는 `FNumberFormattingOptions::DefaultNoGrouping()`. 던전 이름은 `UDungeonDefinitionDA::GetDisplayNameSafe(Definition)`. 값어치는 `UExpeditionSubsys::EvaluateMap(Definition, MapRecord, 0)`. 보이기는 `SelfHitTestInvisible`이 아닌 `HitTestInvisible`, 숨기기는 `Collapsed`. `BindWidgetOptional` 위젯은 null 검사 후 쓴다.

### 3. `UBackpackWdgt`
- `NativeConstruct`: `RefreshBackpack`.
- `RefreshBackpack`: `SyncSlotWidgets(SlotContainer, BackpackSlotCount, BackpackSlots)`, `SyncSlotWidgets(SafePouchContainer, SafePouchSlotCount, SafePouchSlots)`.
- `SyncSlotWidgets`: 헤더 주석대로. 만들 때 `CreateWidget<UUserWidget>(this, SlotWidgetClass)` → `Container->AddChild`. 남으면 `RemoveFromParent`. 기존 칸은 다시 쓴다. `SlotWidgetClass`가 없으면 아무것도 만들지 않는다.

### 4. `UDungeonDefinitionDA::GetDisplayNameSafe`
- 참조가 비면 빈 문구. `LoadSynchronous()` 결과의 `DisplayName`이 있으면 그것, 없으면 `Dungeon.GetAssetName()`.

### 5. `UTownScreenWdgt`
- `GetExpeditionSubsys`: `IsDesignTime()`이면 nullptr, 아니면 게임 인스턴스 서브시스템.
- `NativeConstruct`: `SellPendingButton`·`StorePendingButton`의 `OnClicked`에 `AddUniqueDynamic` → `BuildDepartEntries` → `OnTownStateChanged` 구독 → `Refresh`. `NativeDestruct`: 구독 해제.
- `Refresh`: 헤더 주석 순서. 서브시스템이 없으면 아무것도 하지 않는다.
- `RefreshGold`: `GoldFormat {Gold}`.
- `RefreshPending`: 정산 대기가 없으면 `PendingSection` Collapsed. 있으면 `SelfHitTestInvisible`(자식 버튼은 눌려야 한다), `PendingText` = `PendingFormat`(인자는 이전 `AddPendingSection`과 같다), `StorePendingButton->SetIsEnabled(CanStoreMap())`, `StorageFullNotice`(있으면) = `CanStoreMap()`이면 Collapsed, 아니면 보임.
- `RefreshStoredMaps`: `EmptyStorageNotice`(있으면)는 목록이 비었을 때만 보임. `StoredMapEntries` 수를 `GetStoredMaps().Num()`에 맞춘다(`CreateWidget<UTownStoredMapEntryWdgt>(this, StoredMapEntryClass)` → `StoredMapList->AddChild`, 남으면 `RemoveFromParent` 후 배열에서 제거). 항목마다 `SetStoredMap(Map, EvaluateStoredMap(Map.MapId), CanDepart())`. `StoredMapEntryClass`가 없으면 경고 로그(`LogExpedition`) 한 번 후 건너뛴다.
- `BuildDepartEntries`: `DepartList->ClearChildren()`·`DepartEntries.Reset()` 후 `GetDefault<UExpeditionDS>()->ExpeditionDungeons`마다 `DepartEntryClass` 항목 생성 → `DepartList->AddChild` → `SetDungeon`. 클래스가 없으면 경고 로그.
- `RefreshDepartEntries`: 항목마다 `SetCanDepart(CanDepart())`.
- `HandleSellPendingClicked` → `SellPendingMap()`, `HandleStorePendingClicked` → `StorePendingMap()`. `HandleTownStateChanged` → `Refresh`.

### 6. `UTownStoredMapEntryWdgt`·`UTownDepartEntryWdgt`
- `NativeConstruct`: 버튼 `OnClicked`에 `AddUniqueDynamic`.
- `SetStoredMap`: `MapId` 저장, `InfoText` = `InfoFormat`(인자 `{Dungeon} {MapSeed} {Cells} {Marks} {Total}`, 이전 `MakeMapArguments`와 같다), `DepartButton->SetIsEnabled(bCanDepart)`.
- 보관 항목 버튼: `StartExpeditionWithStoredMap(MapId)`, `SellStoredMap(MapId)`. 서브시스템은 `GetGameInstance()->GetSubsystem<UExpeditionSubsys>()`(디자인 타임이면 nullptr).
- `UTownDepartEntryWdgt::SetDungeon`: 저장 + `LabelText` = `LabelFormat {Dungeon}`. `SetCanDepart`: `DepartButton->SetIsEnabled`. 클릭: `StartNewExpedition(Dungeon.LoadSynchronous())`.

## 수정 가능한 파일
- `RA/Source/RA/Private/Widget/DungeonMapGridWdgt.cpp`
- `RA/Source/RA/Private/Widget/DungeonMapWdgt.cpp`
- `RA/Source/RA/Private/Widget/BackpackWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownScreenWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownStoredMapEntryWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownDepartEntryWdgt.cpp`
- `RA/Source/RA/Private/Data/DungeonDefinitionDA.cpp` (`GetDisplayNameSafe` 본문만)
- 이 요청서의 "완료 보고" 칸

## 데이터
- 새 데이터 없음. 문구는 헤더의 `EditDefaultsOnly` `FText` 기본값, 칸 수는 `UBackpackWdgt::BackpackSlotCount`·`SafePouchSlotCount`.

## 완료 기준
- [ ] `Build.bat -projectfiles` 성공 (결과를 따로 적는다)
- [ ] `RAEditor Win64 Development` 빌드 성공 (결과를 따로 적는다)
- [ ] `// TODO(T006)`이 남아 있지 않다
- [ ] `Tick`·`NativeTick`·`NativePaint`에서 바깥 정보(텍스트)를 고치지 않는다. 텍스트 갱신은 이벤트 핸들러·`ShiftViewedFloor`·`NativeConstruct`에서만 일어난다
- [ ] 구독한 델리게이트를 모두 `NativeDestruct`에서 해제한다
- [ ] 수치·문구·던전 이름을 하드코딩하지 않는다
- [ ] 동작 확인은 T007 위젯 트리 이후 사용자 확인 필요 (PIE는 하지 않는다)

## 에디터에서 해야 할 일
- 없음. WBP 위젯 트리와 테스트 폴더는 T007(Gemini)이 만든다. 빌드 후 기존 `WBP_Dungeon_Map`·`WBP_Town_Screen`은 `BindWidget`이 없어 컴파일 오류가 나는 것이 정상이다(T007에서 해결).

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 프로젝트 파일 재생성 결과:
- 빌드 결과:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 위젯 트리가 T007에서 만들어진다 (T007의 `007_UIWidgetRefresh`에서 확인)
- Architecture.md에 반영할 내용:
- 남은 문제:
