# T037 훈련장 튜토리얼·Esc 시스템 메뉴
- 마일스톤: M3-2
- 담당: Codex
- 브랜치: feat-m3-2-tutorial
- 먼저 읽을 것: README.md 3장(조작 키), Docs/Rules/Architecture.md "타격 피드백·조작 안내·연출 (M3-2)"·"거점 경제 (M2-3)", 아래 구조 파일의 헤더 주석, `RA/Source/RA/Public/Framework/RAPC.h`(클래스 주석의 "시스템 메뉴"·"튜토리얼")

## 구조 (Claude가 미리 만든 파일)
- `Public/Data/TutorialDefinitionDA.h/.cpp` — `FTutorialStep`·`UTutorialDefinitionDA`(완성, 고치지 않는다)
- `Public/Subsystem/TutorialSubsys.h` / `Private/Subsystem/TutorialSubsys.cpp` — `UTutorialSubsys`(본문 비어 있음, `GetNumSteps`만 있음)
- `Public/Level/TrainingZoneVol.h` / `Private/Level/TrainingZoneVol.cpp` — `ATrainingZoneVol`
- `Public/Widget/TutorialWdgt.h` / `Private/Widget/TutorialWdgt.cpp` — `UTutorialWdgt`
- `Public/Widget/SystemMenuWdgt.h` / `Private/Widget/SystemMenuWdgt.cpp` — `USystemMenuWdgt`(`RequestClose`만 있음)
- `ARAPC`: `OpenSystemMenu`·`CloseSystemMenu`·`HandleSystemMenuCloseRequested`(빈 본문, `RAPC.cpp` 끝), `SystemMenuClass`·`SystemMenuZOrder`·`bPauseWhileSystemMenu`·`SystemMenuWidget`, `IsCombatInputEnabled`·`IsMapInputEnabled`·`IsInputLocked`
- `FTownState::bTutorialCompleted`(저장됨), 태그 `Tutorial.Move`·`Tutorial.Dodge`·`Tutorial.Interact`·`Tutorial.Map`·`Tutorial.QuickSlot`(`RATags::Tutorial_*`)
- 선언·시그니처·UPROPERTY는 바꾸지 않는다. 동작 계약은 각 헤더 주석에 있다.

## 할 일
1. `UTutorialSubsys` 본문 — 헤더 "동작 계약" 그대로. 폰 ASC는 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(폰)`, 이벤트 구독은 `AddGameplayEventTagContainerDelegate(BoundEventTags, FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(...))`, 해제는 `RemoveGameplayEventTagContainerDelegate`. `Tutorial` 루트 태그는 `FGameplayTag::RequestGameplayTag("Tutorial")`이 아니라 `RATags::Tutorial_*` 다섯 개와 비교해 거른다(또는 `MatchesTag`로 공통 부모 확인). 거점 상태는 `UExpeditionSubsys`(게임 인스턴스)의 `GetMutableTownState`·`NotifyTownStateChanged`. 로그 카테고리 `LogTutorial`(cpp 안 `DEFINE_LOG_CATEGORY_STATIC`).
2. `ATrainingZoneVol` 본문 — 헤더 "동작 계약" 그대로. 폰 판단은 `IsPlayerControlled()` + 컨트롤러가 `ARAPC`이고 `IsLocalController()`.
3. `UTutorialWdgt` 본문 — 헤더 "동작 계약" 그대로. 형식 문자열은 `FText::FormatNamed`.
4. `USystemMenuWdgt` 본문 — 헤더 "동작 계약" 그대로. 종료는 `UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false)`.
5. `ARAPC` (`Private/Framework/RAPC.cpp`)
   - `OpenSystemMenu`·`CloseSystemMenu`·`HandleSystemMenuCloseRequested` 본문 — `RAPC.h` 클래스 주석 "시스템 메뉴". 시설 화면(`OpenFacilityScreen`·`CloseFacilityScreen`)과 같은 방식(입력 모드·포커스·SetPause)으로 만든다. 열 수 없는 조건: 클래스 없음, `IsInputLocked()`, 3지선다·시설·결과창·교체 팝업이 떠 있음.
   - `OnCloseUI`: 기존 순서(결과창 → 시설 → 지도 → 교체 팝업) 뒤에, 시스템 메뉴가 떠 있으면 `CloseSystemMenu`, 아무것도 닫지 않았고 3지선다가 없으면 `OpenSystemMenu`. 시스템 메뉴가 떠 있을 때 Esc는 메뉴만 닫는다(맨 앞에서 확인).
   - 시스템 메뉴가 떠 있는 동안 이동·회피·공격·조사·지도·층 넘기기·퀵슬롯 입력 무시, 상호작용 안내 숨김(`UpdateInteractPrompt` 조건에 더한다).
   - 튜토리얼 알림: `UTutorialSubsys`(월드)가 있으면 `OnMove`(입력 크기 > 0이고 실제로 이동 입력을 넣을 때) `Tutorial.Move`, `OnDodge`(활성화 성공) `Tutorial.Dodge`, `OnInteract`(대상에 `Interact`를 부름) `Tutorial.Interact`, `OnToggleMap`(지도를 열 때) `Tutorial.Map`, `OnQuickSlot`(`UseQuickSlot` 성공) `Tutorial.QuickSlot`.
   - 연출 관련 코드(`HandleCinematicStateChanged`·`SetHUDHidden`·`IsInputLocked`)는 Claude가 만든 것이니 고치지 않는다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Subsystem/TutorialSubsys.cpp`
- `RA/Source/RA/Private/Level/TrainingZoneVol.cpp`
- `RA/Source/RA/Private/Widget/TutorialWdgt.cpp`
- `RA/Source/RA/Private/Widget/SystemMenuWdgt.cpp`
- `RA/Source/RA/Private/Framework/RAPC.cpp`

## 데이터
- 단계·문구·순서·지급 아이템은 `DA_Tutorial_Training`(`UTutorialDefinitionDA`), 위젯 문구 형식은 `UTutorialWdgt` 기본값, 라벨·조작 안내 문구는 WBP. 코드에 문구·수치를 두지 않는다(로그 제외).
- 단계 초안(T038 Gemini가 다듬는다): 이동(`Tutorial.Move`) → 공격 맞히기(`Event.Rune.BasicHit` ×2) → 3타 피니시(`Event.Rune.ComboFinisherHit`) → 회피(`Tutorial.Dodge` ×2) → 조사(`Tutorial.Interact`) → 지도·배낭(`Tutorial.Map`) → 퀵슬롯(`Tutorial.QuickSlot`, 회복 물약 1개 지급).

## 완료 기준
- [x] Visual Studio 프로젝트 파일 재생성 후 `RAEditor Win64 Development` 빌드 성공 (두 단계 결과를 각각 보고)
- [x] 문구·수치·에셋 이름이 코드에 없다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 019): 새 게임 → 거점 훈련장에서 튜토리얼 시작 → 단계 과제 진행·건너뛰기 → 끝내면 다시 시작하지 않음(저장) / 훈련장 안에서만 공격·Tab / 다른 창이 없을 때 Esc → 시스템 메뉴(게임 멈춤, 조작 안내, 셰이크 끄기, 종료 확인), 다시 Esc → 닫힘

## 에디터에서 해야 할 일
- (Claude가 통합 때) `DA_Tutorial_Training`, `WBP_HUD_Tutorial`, `WBP_System_Menu`, `Lvl_Town`에 `ATrainingZoneVol`·시작 지점·허수아비·조사 대상, 거점·던전 PC BP의 `SystemMenuClass`·거점 PC `HUDWidgetClasses`, 테스트 019

## 완료 보고 (수행자가 작성)

- 변경한 파일
  - `Private/Subsystem/TutorialSubsys.cpp`, `Private/Level/TrainingZoneVol.cpp`
  - `Private/Widget/TutorialWdgt.cpp`, `Private/Widget/SystemMenuWdgt.cpp`, `Private/Framework/RAPC.cpp`
  - 이 요청서의 완료 기준과 보고
- 동작 설명
  1. 거점이 열리고 `FTownState::bTutorialCompleted`가 false면, `ATrainingZoneVol`이 다음 틱부터 로컬 폰을 기다린다. 폰을 시작 지점으로 옮기면 `UTutorialSubsys`가 첫 단계를 시작한다.
  2. 로컬 폰이 훈련장에 들어오면 볼륨이 전투·지도 입력을 켜고, 나가면 진입 시의 설정을 복구한다.
  3. `ARAPC`가 처리한 입력과 폰 ASC의 타격 이벤트를 서브시스템이 받는다. 현재 단계의 태그와 일치할 때만 횟수가 늘고, 단계가 바뀔 때 설정된 아이템을 지급하고 HUD를 갱신한다.
  4. 마지막 단계를 끝내거나 건너뛰면 ASC 구독을 해제하고 거점의 완료 플래그를 기존 저장 흐름에 전달한다. 정상 완료 시 잠시 완료 안내를 띄우고 건너뛰면 바로 접는다. 진행 중 폰이 제거되면 완료 처리 없이 구독과 진행 상태를 정리한다.
  5. Esc는 열린 시스템 메뉴를 먼저 닫는다. 그 외에는 결과·의뢰 완료 화면, 시설, 지도, 교체 팝업 순으로 닫고, 닫을 창이나 룬 선택이 없으면 시스템 메뉴를 연다. 메뉴에는 조작 안내가 보이고 카메라 셰이크 설정, 종료 확인, 진행 중인 튜토리얼 건너뛰기를 제공한다. 메뉴가 열려 있는 동안에는 게임플레이 입력과 상호작용 안내를 차단한다.
- 에디터 조정
  - 단계·문구·횟수·지급 아이템은 `DA_Tutorial_Training`의 `Steps`와 `CompletedMessage`에서 관리한다. 위젯 형식과 완료 문구의 표시 시간은 `UTutorialWdgt` 기본값에서 조정한다.
  - 볼륨 인스턴스의 `TutorialDefinition`, `TutorialStartPoint`, `TutorialStartTimeout`, `bEnableCombatInput`, `bEnableMapInput`을 설정한다. 폰 대기 재시도 간격은 헤더 계약의 0.1초를 사용한다.
  - 거점·던전 PC BP의 `SystemMenuClass`, `SystemMenuZOrder`, `bPauseWhileSystemMenu`를 설정한다. 메뉴 라벨과 조작 안내는 WBP에서 편집하고, `IA_CloseUI`의 `Trigger When Paused` 설정을 확인한다.
- 검증
  - Visual Studio 프로젝트 파일 재생성 성공. UE 5.8.4의 공식 UnrealBuildTool `-projectfiles`로 `RA.sln`과 `RA.slnx`를 생성했다.
  - RAEditor / Win64 / Development 빌드 성공. 첫 컴파일에서 확인한 `RAPC.cpp`의 튜토리얼 헤더 누락을 수정한 뒤 두 단계를 다시 실행했다. NarshaMCP 의존성 경고가 출력됐다.
- 테스트 폴더는 Claude가 통합 때 `Content/RA/Test/` 아래 테스트 019로 만든다. 전용 레벨과 GameMode를 만들고 기존 플레이어와 PC BP는 테스트에 필요한 설정에 맞춰 재사용한다. 설정 변경이 필요하면 테스트 전용 BP를 사용한다.
- 사용자 확인 절차
  1. 새 게임에서 훈련장으로 이동되는지 보고, 이동 → 타격·피니시 → 회피 → 조사 → Tab → 퀵슬롯 사용 순으로 진행한다. HUD 진행도와 완료 문구를 확인한다. 훈련장 밖에서는 전투·Tab이 거점 기본 설정으로 돌아와야 한다.
  2. 별도 새 게임에서 HUD 또는 Esc 메뉴로 건너뛴다. 두 경로 모두 안내가 사라지고, 저장을 사용하는 세션에서 재진입했을 때 완료·건너뛰기 각각 튜토리얼이 다시 시작되지 않아야 한다.
  3. 지도나 시설을 연 상태에서 Esc로 해당 창을 닫은 뒤 다시 Esc로 시스템 메뉴를 연다. 일시정지·조작 안내·셰이크 체크·종료 확인을 확인하고 Esc 또는 계속 버튼으로 닫는다. 탐사 중에는 종료 경고가 표시돼야 한다.
- Architecture.md 반영 사항은 기존 `ARAPC` 클래스 표의 Esc 설명을 위 닫기 순서와 시스템 메뉴 진입으로 갱신하는 것이다. M3-2의 클래스 구조 설명은 구현과 일치한다.
- 통합 단계에서 `CompletedPanel`을 `TutorialRoot` 바깥에 배치하고, 훈련장 볼륨과 폰 충돌 컴포넌트가 겹침 이벤트를 생성하는지 확인한다. 에셋 연결과 PIE는 사용자 확인 필요 상태다.
