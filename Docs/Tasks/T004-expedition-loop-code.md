# T004 출정·귀환·지도 판매/보관 코드 본문
- 마일스톤: M1-4
- 담당: Codex
- 브랜치: `feat-m1-4-expedition-code` (`feat-m1-4-structure` 머지 후 `main`에서 만든다)
- 먼저 읽을 것: README.md 2장·6.3·7.3, `Docs/Rules/Architecture.md`의 "출정·귀환·지도 보관" 기술 결정과 "던전 층 구조"

> **시범 분담 (M1-4):** Codex는 **선언된 함수의 본문과 빌드 검증만** 한다. 에디터 에셋·테스트 폴더·`Architecture.md`·`Milestones.md`는 T005(Gemini)가 한다. 선언·시그니처는 바꾸지 않는다(아래 "허용한 추가"만 예외).

## 구조 (Claude가 미리 만든 파일)
| 파일 | 내용 |
| :--- | :--- |
| `RA/Source/RA/Public/Data/ExpeditionData.h` | `FMapValuation`, `FStoredMap`, `FTownState`, `FExpeditionLaunch`, `FExpeditionResult` (완성, 수정하지 않는다) |
| `Public/Data/ExpeditionDS.h` / `Private/Data/ExpeditionDS.cpp` | `UExpeditionDS` (프로젝트 설정 > Game > Expedition) |
| `Public/Subsystem/ExpeditionSubsys.h` / `Private/Subsystem/ExpeditionSubsys.cpp` | `UExpeditionSubsys` (게임 인스턴스 서브시스템) |
| `Public/Level/DungeonReturnAct.h` / `Private/Level/DungeonReturnAct.cpp` | `ADungeonReturnAct` (1층 입구 귀환 지점) |
| `Public/Framework/TownPC.h` / `Private/Framework/TownPC.cpp` | `ATownPC` (거점 컨트롤러) |
| `Public/Widget/TownScreenWdgt.h` / `Private/Widget/TownScreenWdgt.cpp` | `UTownScreenWdgt` (거점 화면, Slate) |
| `Public/Subsystem/DungeonSubsys.h` | 추가: `BuildDungeonWithMap`, private `RunEnteredRooms` |
| `Public/Data/DungeonDefinitionDA.h` | 추가: `ReturnClass`, `DungeonLevel` |
| `Public/Level/DungeonGridAct.h` | 추가: `bUseExpeditionLaunch` |
| `RA.Build.cs` | `DeveloperSettings` 모듈 추가 |

`.cpp`는 빈 본문(기본값 반환)으로 빌드가 통과하는 상태다. 각 함수의 동작 계약은 헤더 주석에 있고, 아래는 그 요약과 구현 세부다.

**허용한 추가:** `UDungeonSubsys`의 `BuildDungeon`과 `BuildDungeonWithMap`이 본문을 나누도록 `DungeonSubsys.h`의 **private** 구역에 도우미 함수 1개를 선언해도 된다. 그 밖의 도우미는 `.cpp`의 익명 네임스페이스에 둔다.

## 할 일

### 1. `UExpeditionDS` (`ExpeditionDS.cpp`)
- 생성자: `CategoryName = TEXT("Game")`, `SectionName = TEXT("Expedition")`.

### 2. `UExpeditionSubsys` (`ExpeditionSubsys.cpp`)
설정은 `GetDefault<UExpeditionDS>()`로 읽는다. 상태가 바뀌는 함수는 끝에 `OnTownStateChanged.Broadcast()`. 중요한 일(출정·귀환·판매·보관·임시 룬 비움 개수)은 `LogExpedition`으로 남긴다.

| 함수 | 동작 |
| :--- | :--- |
| `Initialize` | `TownState.bInitialized`가 false면 `Gold = StartingGold`, `bInitialized = true`. |
| `EvaluateMap` (static) | `VisitedCells = Record.GetTotalVisitedCells()`, `SurveyedMarks = Record.GetTotalSurveyedMarks()`. `Dungeon`이 있으면 `CellGold = VisitedCells × GoldPerVisitedCell`, `MarkGold = SurveyedMarks × GoldPerSurveyedMark`, 없으면 0. `QuestReward` = 인자. `Total` = 세 값의 합. |
| `EvaluatePendingMap` | `PendingResult.bValid`가 아니면 빈 값. 던전을 `LoadSynchronous` → `EvaluateMap(던전, Record, GetQuestReward(던전, Record))`. |
| `EvaluateStoredMap` | 찾지 못하면 빈 값. `EvaluateMap(던전, Record, 0)`. |
| `StartNewExpedition` | `CanDepart()`·`Dungeon`·`Dungeon->DungeonLevel`이 유효해야 한다. `ActiveLaunch = {bActive=true, Dungeon, CarriedMap 빈 값}` → `OpenLevel(DungeonLevel)`. 레벨을 열지 못하면 `ActiveLaunch`를 되돌리고 false. |
| `StartExpeditionWithStoredMap` | `CanDepart()`, 지도 찾기, 그 던전과 `DungeonLevel` 유효. `ActiveLaunch = {true, 지도.Dungeon, CarriedMap = 지도}` → 보관함에서 제거 → `OpenLevel`. 실패하면 보관함·`ActiveLaunch`를 되돌린다. |
| `FinishExpedition` | 월드는 `ReturningPawn` 또는 게임 인스턴스에서 얻는다. ① `ReturningPawn`의 `URuneCombatComp`(`FindComponentByClass`)가 있으면 비운 개수(`GetRunTempRunes().Num()`)를 로그로 남기고 `ClearRunTempRunes()`. ② `bSurvived`이고 `UDungeonSubsys::HasDungeon()`이면 `PendingResult = {true, GetDefinition(), GetMapRecord(), ActiveLaunch.CarriedMap.MapId}`. 이미 대기 중인 정산이 있으면 경고 로그 후 덮어쓴다. `!bSurvived`면 `PendingResult`를 비운다(들고 간 지도도 잃는다). ③ `ActiveLaunch` 비우기 → 브로드캐스트 → `OpenLevel(TownLevel)`의 결과를 반환. |
| `SellPendingMap` | 대기 정산이 없으면 0. `EvaluatePendingMap().Total`을 `Gold`에 더하고 `PendingResult` 비우기. 받은 골드 반환. |
| `StorePendingMap` | 대기 정산이 없거나 `!CanStoreMap()`이면 false. `FStoredMap{ MapId = SourceMapId가 유효하면 그대로, 아니면 FGuid::NewGuid(), Dungeon, Record }`를 `StoredMaps` 끝에 추가 → `PendingResult` 비우기. |
| `SellStoredMap` | 찾지 못하면 0. `EvaluateStoredMap(MapId).Total`을 `Gold`에 더하고 보관함에서 제거. 받은 골드 반환. |
| `FindStoredMap` | `MapId`가 같은 항목을 복사해 true. |
| `CanStoreMap` | `StoredMaps.Num() < MaxStoredMaps`. |
| `CanDepart` | `!PendingResult.bValid && !ActiveLaunch.bActive`. |
| `SetTownState` | 통째로 바꾸고 브로드캐스트. |
| `GetQuestReward` | 그대로 `return 0;` (M3-1 자리. 주석 유지) |
| `OpenLevel` | `Level.IsNull()`이면 에러 로그 후 false. 아니면 `UGameplayStatics::OpenLevelBySoftObjectPtr(GetGameInstance(), Level)` 후 true. |

### 3. `ADungeonReturnAct` (`DungeonReturnAct.cpp`)
- 생성자·`BeginPlay`는 `ADungeonStairsAct`와 같은 구성으로 만든다: `Root`(루트), `Mesh`(엔진 큐브를 계단과 같은 치수로 납작하게, 충돌 없음), `InteractSphere`(계단과 같은 반경, Pawn과 겹침만), `BeginPlay`에서 머티리얼 `"Color"` 파라미터에 `ReturnColor`.
- `CanInteract_Implementation`: 폰이 유효하고 그 ASC에 `RATags::State_Dead`가 없으면 true.
- `Interact_Implementation`: `CanInteract`가 false면 무시. `OnReturnRequested(폰)` → `UExpeditionSubsys::FinishExpedition(폰, true)`.

### 4. `UDungeonSubsys` (`DungeonSubsys.cpp`)
- `SpawnLayoutModules`: 지형의 `FloorIndex == 0`이면 귀환 지점을 스폰한다. 클래스 = `Definition.ReturnClass`(비면 `ADungeonReturnAct::StaticClass()`). 위치 = 입구 칸 중심(계단과 같은 계산) + `Origin.TransformVector(클래스 CDO의 GetSpawnOffset())`, 회전 = `Origin.Rotator()`. `OutActors`에 더한다. (에디터 미리보기에도 보이는 것이 맞다)
- `BuildDungeonWithMap`: `BuildDungeon`과 같은 흐름에 `MapSeed = CarriedRecord.MapSeed`를 쓴다. 지도 기록을 비우고 `Floors`를 층 수로 맞춘 **직후, 1층을 짓기 전에** 층마다(두 배열 길이 중 작은 쪽까지) `VisitedCells`·`SurveyedMarks`를 복사한다. `OpenedWalls`는 복사하지 않는다. 로그에 "지도 들고 출정: MapSeed, 미리 그린 칸 수, 표식 수"를 남긴다.
- `RunEnteredRooms`: `BuildDungeon`·`BuildDungeonWithMap`·`ClearDungeon`에서 비운다(층 이동 때는 비우지 않는다).
- `HandleCellEntered`: RoomEnter 판정을 바꾼다. 방이면 키 `FIntVector(X, Y, CurrentFloor)`가 `RunEnteredRooms`에 없을 때 추가하고 발동한다. `bRoomEnterOnRevisit`면 매번 발동. `OnCellEntered`의 `bFirstVisit`는 지금처럼 지도 기록 기준으로 둔다.

### 5. `ADungeonGridAct::BuildDungeon` (`DungeonGridAct.cpp`)
- 헤더의 `bUseExpeditionLaunch` 주석대로: 켜져 있고 게임 인스턴스의 `UExpeditionSubsys::IsExpeditionActive()`면 출정 정보로 짓는다. 출정 던전(`LoadSynchronous`)이 없으면 이 액터의 `Dungeon`. 들고 간 지도(`CarriedMap.IsValid()`)가 있으면 `BuildDungeonWithMap(던전, CarriedMap.Record, 0, 위치)`, 없으면 `BuildDungeon(던전, 0, 0, 위치)`. 그 뒤 입구 이동은 지금과 같다.
- 출정이 없으면 지금 코드 그대로. 에디터 미리보기는 바꾸지 않는다.

### 6. `ATownPC` (`TownPC.cpp`)
- 생성자: `bShowMouseCursor = true`.
- `BeginPlay`: 로컬 컨트롤러이고 `TownScreenClass`가 있으면 위젯 생성 → `AddToViewport` → `FInputModeUIOnly`(포커스 = 위젯의 `TakeWidget()`) → `SetShowMouseCursor(true)`. 클래스가 없으면 경고 로그.

### 7. `UTownScreenWdgt` (`TownScreenWdgt.cpp`)
- 화면 구성과 버튼은 헤더 주석 그대로. 상태는 갖지 않고 매번 서브시스템에서 읽는다.
- `RebuildWidget`: `SBorder`(브러시 `FCoreStyle::Get().GetBrush("WhiteBrush")`, 색 `PanelColor`, 여백 `PanelPadding`) 안에 `SScrollBox` → `SAssignNew(ContentBox, SVerticalBox)`. 만든 뒤 `Refresh()`하고 테두리를 반환한다.
- `Refresh`: `ContentBox`가 없으면 끝. 비우고(`ClearChildren`) 서브시스템이 없으면(디자이너 미리보기 등) 제목만. 있으면 `AddHeaderSection` → `AddPendingSection` → `AddStoredMapsSection` → `AddDepartSection`. 구역 사이 간격 `SectionSpacing`.
- 글자: `STextBlock`, 글꼴 `FCoreStyle::GetDefaultFontStyle("Regular", FontSize)`(제목은 `TitleFontSize`), 색 `TextColor`. 문구는 헤더의 `FText` 프로퍼티를 `FText::Format`(이름 있는 인자, 헤더 주석의 이름)으로 채운다. 숫자는 `FText::AsNumber`, MapSeed는 그룹 구분 없이 `FText::AsNumber(값, &FNumberFormattingOptions::DefaultNoGrouping())`.
- 던전 이름: 소프트 참조를 `LoadSynchronous` → `DisplayName`, 비어 있으면 에셋 이름.
- 버튼: `SButton` + `OnClicked(FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleXxx, 인자))`. 출정 버튼 `IsEnabled = CanDepart()`, 보관 버튼 `IsEnabled = CanStoreMap()`.
- 핸들러는 서브시스템 함수만 부르고 `FReply::Handled()`. 화면 갱신은 `OnTownStateChanged` → `HandleTownStateChanged` → `Refresh`로 한다.
- `NativeConstruct`에서 `OnTownStateChanged.AddDynamic`, `NativeDestruct`에서 `RemoveDynamic`.

## 수정 가능한 파일
- `RA/Source/RA/Private/Data/ExpeditionDS.cpp`
- `RA/Source/RA/Private/Subsystem/ExpeditionSubsys.cpp`
- `RA/Source/RA/Private/Level/DungeonReturnAct.cpp`
- `RA/Source/RA/Private/Framework/TownPC.cpp`
- `RA/Source/RA/Private/Widget/TownScreenWdgt.cpp`
- `RA/Source/RA/Private/Subsystem/DungeonSubsys.cpp`
- `RA/Source/RA/Private/Level/DungeonGridAct.cpp`
- `RA/Source/RA/Public/Subsystem/DungeonSubsys.h` (private 도우미 선언 1개만)
- `Docs/Tasks/T004-expedition-loop-code.md` (완료 기준 체크·완료 보고)

## 데이터
- 수치는 모두 기존 데이터를 쓴다: `UDungeonDefinitionDA::GoldPerVisitedCell`·`GoldPerSurveyedMark`(옛 광산 5 / 25), `UExpeditionDS::StartingGold`·`MaxStoredMaps`, `ADungeonReturnAct::ReturnOffset`·`ReturnColor`, `UTownScreenWdgt`의 문구·스타일 프로퍼티. 코드에 새 수치를 적지 않는다.

## 완료 기준
- [x] `Build.bat -projectfiles`(AGENTS.md 6장) 성공
- [x] `RAEditor Win64 Development` 빌드 성공
- [x] 선언·시그니처를 바꾸지 않았다(허용한 private 도우미 1개 제외)
- [x] 코드에 던전·룬·레벨 이름이 없다. 수치는 위 "데이터"의 프로퍼티에서만 읽는다
- [x] 새로 쓴 줄 포함 모든 파일이 CRLF다
- [ ] 동작 확인은 T005 테스트 폴더에서 사용자가 한다(PIE 금지) — 사용자 확인 필요

## 에디터에서 해야 할 일
- T005에서 거점 레벨·게임 모드·컨트롤러·위젯을 연결한다. 던전 정의의 `DungeonLevel`, 그리드의 `bUseExpeditionLaunch`, 프로젝트 설정의 `TownLevel`·`ExpeditionDungeons`를 지정한다.
- T005에서 `Content/RA/Test/006_ExpeditionLoop`를 만들고 사용자 확인 절차를 연결한다.

## 완료 보고 (수행자가 작성)
- 변경한 파일
  - `Private/Data/ExpeditionDS.cpp`, `Private/Subsystem/ExpeditionSubsys.cpp`
  - `Private/Level/DungeonReturnAct.cpp`, `Private/Level/DungeonGridAct.cpp`
  - `Private/Framework/TownPC.cpp`, `Private/Widget/TownScreenWdgt.cpp`
  - `Private/Subsystem/DungeonSubsys.cpp`, `Public/Subsystem/DungeonSubsys.h` (private 도우미 선언 1개)
  - 이 요청서의 완료 기준과 완료 보고
- 프로젝트 파일 재생성 결과는 UE 5.8.4의 `Build.bat -projectfiles` 성공. Visual Studio 2022의 .NET 10 C# 프로젝트 지원 안내와 로컬 NarshaMCP 의존성 경고가 출력됐다.
- 빌드 결과는 UE 5.8.4의 `RAEditor / Win64 / Development` 성공. 층별 지형 캐시 보완 후 프로젝트 파일 재생성과 빌드를 다시 실행했다. 로컬 NarshaMCP 의존성 경고가 출력됐다.
- 동작 설명
  1. 거점 화면에서 던전 또는 보관 지도를 고르면 `UExpeditionSubsys`가 출정 정보를 남기고 던전 레벨을 연다. 들고 가는 지도는 그동안 보관함에서 빠진다.
  2. `ADungeonGridAct`가 출정 정보를 읽어 던전을 짓는다. 보관 지도로 출정하면 `MapSeed`·층별 방문 칸·조사 표식을 복원하고 `RunSeed`와 부순 벽 기록을 새로 시작한다. 기록을 가진 층의 지형을 캐시해 출정 직후 Tab 지도에서 볼 수 있다. 룸 진입 훅은 이번 출정에서 실제로 들어간 방을 기준으로 판단한다.
  3. 살아 있는 플레이어가 1층 입구의 귀환 판에서 E를 누르면 `ADungeonReturnAct`가 귀환을 요청한다. `UExpeditionSubsys`가 임시 룬을 비우고 합산 지도 기록을 정산 대기로 남긴 뒤 거점 레벨을 연다. 사망을 알리는 호출은 이번 지도 기록을 비운다.
  4. `UTownScreenWdgt`에 층 전체 방문 칸·표식과 판매가가 표시된다. 판매하면 골드가 증가하고, 보관하면 지도를 다시 들고 출정할 수 있다. 정산 대기 중에는 출정 버튼이 꺼지고 보관함이 가득 차면 보관 버튼이 꺼진다.
  - 조정 위치는 프로젝트 설정 **Game → Expedition**의 `TownLevel`, `ExpeditionDungeons`, `StartingGold`, `MaxStoredMaps`와 던전 정의의 `DungeonLevel`, `ReturnClass`, `GoldPerVisitedCell`, `GoldPerSurveyedMark`, `bRoomEnterOnRevisit`이다. 귀환 위치·색은 귀환 클래스의 `ReturnOffset`·`ReturnColor`, 화면 문구·스타일은 거점 위젯 클래스 기본값에서 조정한다.
  - 의뢰 완료금은 M3-1까지 0이다. 거점 자산 저장과 지도 외 사망·귀환 정산은 M2-6에서 연결한다. 레벨 이동 반환값은 이동 요청 여부를 나타내며 실제 레벨 로드는 이후 엔진이 처리한다.
- 테스트 폴더는 T004에서 생성하지 않았다. T005에서 `Content/RA/Test/006_ExpeditionLoop`(`GM_Test_ExpeditionLoop`, `Lvl_Test_ExpeditionLoop`)를 구성해 연결했다 — 사용자 확인 필요.
  - 거점에서 출정하고 칸 방문·표식 조사 후 1층 귀환 판에서 E를 눌러 지도와 판매가가 표시되는지 확인한다. 보관·재출정 후 `MapSeed`와 지형 CRC가 같고 `RunSeed`가 바뀌는지, 이전 층의 지도 기록이 보이고 금 간 벽이 닫혀 있는지 확인한다. 다시 귀환해 판매가만큼 골드가 증가하는지 확인한다.
- Architecture.md에 반영할 내용은 출정·거점 상태와 판매가 소유권(`UExpeditionSubsys`), 1층 귀환 지점(`ADungeonReturnAct`), 거점 UI 연결(`ATownPC`·`UTownScreenWdgt`), 재출정 기록 복원과 층 지형 캐시, 출정별 방 진입 판정이다. T005에서 클래스별 역할과 블루프린트 연결 현황에 반영한다. 기존 층 구조 설명의 “지어 본 층”에는 보관 지도에서 복원해 지형을 미리 계산한 층도 포함된다.
- 남은 문제는 T005 에셋·설정 연결과 사용자 PIE 확인이다.
