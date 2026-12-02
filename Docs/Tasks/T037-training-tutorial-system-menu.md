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
- [ ] `Build.bat -projectfiles` 후 `RAEditor Win64 Development` 빌드 성공 (두 단계 결과를 각각 보고)
- [ ] 문구·수치·에셋 이름이 코드에 없다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 019): 새 게임 → 거점 훈련장에서 튜토리얼 시작 → 단계 과제 진행·건너뛰기 → 끝내면 다시 시작하지 않음(저장) / 훈련장 안에서만 공격·Tab / 다른 창이 없을 때 Esc → 시스템 메뉴(게임 멈춤, 조작 안내, 셰이크 끄기, 종료 확인), 다시 Esc → 닫힘

## 에디터에서 해야 할 일
- (Claude가 통합 때) `DA_Tutorial_Training`, `WBP_HUD_Tutorial`, `WBP_System_Menu`, `Lvl_Town`에 `ATrainingZoneVol`·시작 지점·허수아비·조사 대상, 거점·던전 PC BP의 `SystemMenuClass`·거점 PC `HUDWidgetClasses`, 테스트 019

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더: 테스트 없음: Claude가 통합 때 019를 만든다
- Architecture.md에 반영할 내용:
- 남은 문제:
