# T031 구출 사망 흐름과 정산 결과창 본문
- 마일스톤: M2-6
- 담당: Codex
- 브랜치: feat-m2-6-death-ui
- 먼저 읽을 것: README.md 1장 "다른 모험가의 구출", 6.3, Docs/Rules/Architecture.md "귀환·구출 정산과 저장 (M2-6)"·"거점 경제 (M2-3)"(시설 화면 열기·닫기 흐름)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Player/PlayerChar.h` — `HandleDeath` override, `OnPlayerDied`(BP 이벤트), private `StartRescue`·`RescueTimerHandle`
- `RA/Source/RA/Public/Framework/RAPC.h` — `HandlePawnDied`·`IsPawnDead`·`OpenReportScreen`·`CloseReportScreen`·`IsReportOpen`, `DeathNoticeClass`·`ReportWidgetClass`·`DeathNoticeWidget`·`ReportWidget`·`bPawnDead`·`HandleReportCloseRequested`
- `RA/Source/RA/Public/Widget/ExpeditionReportWdgt.h` / `Private/Widget/ExpeditionReportWdgt.cpp` — `UExpeditionReportWdgt`
- 정산 데이터 `FExpeditionReport`(`Public/Data/ExpeditionData.h`), `UExpeditionSubsys::HasLastReport`·`GetLastReport`·`ClearLastReport`, `UExpeditionDS::RescueDelay`
- 선언·시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `APlayerChar::HandleDeath`·`StartRescue` (헤더 계약). `StartRescue`는 `UExpeditionSubsys::FinishExpedition(this, false)`만 부른다(정산은 T030). 타이머는 `GetWorldTimerManager().SetTimer`.
2. `ARAPC`
   - `HandlePawnDied`: 헤더 계약대로. 3지선다 닫기는 `URuneChoiceSubsys`의 기존 취소 함수를 쓴다.
   - 입력: `bPawnDead`면 이동·회피·공격·조사·지도·지도 층·퀵슬롯·Esc 핸들러가 바로 돌아간다. 결과창이 떠 있으면 시설 화면과 같은 입력을 무시한다(기존 `IsFacilityOpen` 검사 자리에 `IsReportOpen`도 함께). 상호작용 안내도 결과창이 떠 있으면 숨긴다.
   - Esc(`OnCloseUI`): 결과창이 떠 있으면 가장 먼저 `CloseReportScreen`.
   - `BeginPlay` 끝: `ReportWidgetClass`가 있고 `UExpeditionSubsys::HasLastReport()`면 `OpenReportScreen`.
   - `OpenReportScreen`: 위젯 생성 → `ShowReport(GetLastReport())` → `OnCloseRequested`에 `HandleReportCloseRequested` 연결 → 뷰포트 → 커서 보이기·UI와 게임 입력 모드(시설 화면 열기와 같은 방식).
   - `CloseReportScreen`: 위젯 내리기 → `ClearLastReport` → 기존 게임 입력 모드 복구 함수.
3. `UExpeditionReportWdgt` 본문 (헤더 계약). 룬 표시 이름은 에셋 매니저로 룬 정의를 동기 로드해 `URuneDefinitionDA::DisplayName`, 무기·방어구 이름은 `UWeaponDefinitionDA`(에셋 매니저 동기 로드)·`UArmorDefinitionDA::Resolve`, 등급 이름은 `UEquipmentDS::FindGrade`. 이미 있는 위젯(`UTownEquipEntryWdgt`·`UTownSellEntryWdgt` 등)이 이름을 가져오는 방식을 그대로 따른다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Player/PlayerChar.cpp`
- `RA/Source/RA/Private/Framework/RAPC.cpp`
- `RA/Source/RA/Private/Widget/ExpeditionReportWdgt.cpp`

## 데이터
- 없음. 문구 형식은 `UExpeditionReportWdgt`의 `EditDefaultsOnly` 기본값, 라벨·안내는 WBP(통합 때 Claude).

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 수치가 하드코딩되지 않고 에디터에서 수정 가능 (구출 대기 시간 = `UExpeditionDS::RescueDelay`)
- [ ] 테스트 폴더 `Content/RA/Test/017_Settlement`에서 동작 확인 (Claude가 통합하며 만든다, 사용자 확인 필요)
- [ ] 던전에서 체력 0 → 입력이 멈추고 쓰러짐 안내 → `RescueDelay` 뒤 거점으로 이동
- [ ] 3지선다·교체 팝업·지도가 떠 있을 때 죽어도 화면이 정리되고 게임이 멈춘 채 남지 않는다
- [ ] 거점에 도착하면 결과창이 한 번 뜨고, 닫기 버튼·Esc로 닫으면 다시 뜨지 않는다

## 에디터에서 해야 할 일
- (Codex는 만들지 않는다. Claude가 통합 때) `WBP_Town_Report`(`UExpeditionReportWdgt`, `ItemEntryClass` = `WBP_Town_ItemEntry`), 쓰러짐 안내 `WBP_HUD_DeathNotice`(일반 UserWidget), `PC_Player.DeathNoticeClass`, `PC_Player_Town.ReportWidgetClass`, 테스트 017

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: (Claude가 통합 때 작성)
- Architecture.md에 반영할 내용:
- 남은 문제:
