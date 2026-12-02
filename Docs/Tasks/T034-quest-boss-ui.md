# T034 의뢰·보스 UI 위젯 본문
- 마일스톤: M3-1
- 담당: Codex
- 브랜치: feat-m3-1-quest-ui
- 먼저 읽을 것: README.md 7.3(길드 의뢰), Docs/Rules/Architecture.md "UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신"·"보스·의뢰 (M3-1)", `RA/Source/RA/Public/Subsystem/QuestSubsys.h`, `Data/QuestDefinitionDA.h`, `Subsystem/EnemyEncounterSubsys.h`(OnBossChanged·OnEnemyKilled), 기존 예시 `Widget/ExpeditionReportWdgt.cpp`·`Widget/TownStoredMapListWdgt.cpp`(항목 재사용)·`Widget/QuickSlotBarWdgt.cpp`(HUD 구독)

## 구조 (Claude가 미리 만든 파일)
- `Public/Widget/TownQuestBoardWdgt.h` / `Private/Widget/TownQuestBoardWdgt.cpp` — 출정 게시판 의뢰 목록
- `Public/Widget/TownQuestEntryWdgt.h` / `.cpp` — 의뢰 한 줄
- `Public/Widget/QuestTrackerWdgt.h` / `.cpp` — 던전 HUD 의뢰 진행
- `Public/Widget/BossHealthBarWdgt.h` / `.cpp` — 화면 위 보스 체력 바
- `Public/Widget/QuestCompleteWdgt.h` / `.cpp` — 결과창 뒤 의뢰 완료 화면 (`ShowQuest`만 빈 자리)
- `Public/Widget/ExpeditionReportWdgt.h` — 의뢰 구역 바인딩(`QuestSection`·`QuestText`·`QuestRewardList`)과 문구 3개 추가. 본문은 기존 `ExpeditionReportWdgt.cpp`의 `ShowReport`에 더한다
- 의뢰 판정·보상·완료 화면 띄우기(`UQuestSubsys`·`UExpeditionSubsys::FinishExpedition`·`ARAPC::CloseReportScreen`)는 Claude가 이미 구현했다. 위젯은 읽고 표시만 한다.
- 선언·시그니처·UPROPERTY는 바꾸지 않는다. 동작 계약은 각 헤더 주석에 있다.

## 할 일
1. `UTownQuestBoardWdgt`: 구독·해제, `Refresh`(항목 재사용, 남는 항목 Collapsed, `EmptyNotice`).
2. `UTownQuestEntryWdgt::SetQuest`: 이름·설명·조건 줄(`GetConditionStates(의뢰, nullptr)`)·보상 줄·완료 표시. 룬 이름은 `UAssetManager`로 `URuneDefinitionDA`를 동기 로드(`DisplayName`, 비면 에셋 이름). 아이템 이름은 `UItemDefinitionDA::Resolve`.
3. `UQuestTrackerWdgt`: 월드 서브시스템 4개 이벤트 구독·해제, `Refresh`, 자신은 HitTestInvisible.
4. `UBossHealthBarWdgt`: `OnBossChanged` 구독, `BindBoss`/`UnbindBoss`(ASC 속성 변경 델리게이트 핸들 관리), `UpdateBar`, 처음 숨김, HitTestInvisible. 보스가 죽으면(OnBossChanged false) 숨긴다.
5. `UQuestCompleteWdgt::ShowQuest`.
6. `UExpeditionReportWdgt::ShowReport`에 의뢰 구역 처리 추가(헤더 주석 "의뢰 (M3-1)" 줄). 기존 처리는 바꾸지 않는다. `FillItemList`를 `QuestRewardList`에도 쓴다.
- 문구는 모두 헤더의 `EditDefaultsOnly` 형식(`FText::Format` 이름 인자)으로 만든다. 코드에 한국어 문구를 새로 적지 않는다.
- 갱신은 이벤트에서만 한다(NativeTick 쓰지 않음).

## 수정 가능한 파일
- `RA/Source/RA/Private/Widget/TownQuestBoardWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownQuestEntryWdgt.cpp`
- `RA/Source/RA/Private/Widget/QuestTrackerWdgt.cpp`
- `RA/Source/RA/Private/Widget/BossHealthBarWdgt.cpp`
- `RA/Source/RA/Private/Widget/QuestCompleteWdgt.cpp`
- `RA/Source/RA/Private/Widget/ExpeditionReportWdgt.cpp`

## 데이터
- 의뢰 데이터 `DA_Quest_OldMine`(`UQuestDefinitionDA`)는 Claude가 통합 때 만든다. 위젯은 특정 의뢰 이름을 참조하지 않는다.

## 완료 기준
- [ ] `Build.bat -projectfiles` 후 `RAEditor Win64 Development` 빌드 성공 (결과 두 단계를 각각 보고)
- [ ] 문구·색이 하드코딩되지 않고 WBP/클래스 기본값에서 수정 가능
- [ ] 위젯이 이벤트에서만 갱신된다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 018): 출정 게시판에 의뢰·조건·보상·완료 표시 / 던전 HUD에 경계석·보스 진행 / 보스 칸 진입 시 체력 바, 처치 시 사라짐 / 귀환 결과창 의뢰 구역 / 결과창 닫으면 완료 화면

## 에디터에서 해야 할 일
- (Claude가 통합 때) `WBP_Town_QuestBoard`·`WBP_Town_QuestEntry`(→ `WBP_Town_Depart`에 배치), `WBP_HUD_QuestTracker`·`WBP_HUD_BossBar`(→ `PC_Player.HUDWidgetClasses`), `WBP_Town_QuestComplete`(→ `PC_Player_Town.QuestCompleteWidgetClass`), `WBP_Town_Report`에 의뢰 구역 추가

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더: (Claude가 통합 때 만든다)
- Architecture.md에 반영할 내용:
- 남은 문제:
