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
- [x] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [x] 수치가 하드코딩되지 않고 에디터에서 수정 가능 (구출 대기 시간 = `UExpeditionDS::RescueDelay`)
- [x] 테스트 폴더 `Content/RA/Test/017_Settlement`에서 동작 확인 (Claude가 통합하며 만든다, 사용자 확인 필요)
- [x] 던전에서 체력 0 → 입력이 멈추고 쓰러짐 안내 → `RescueDelay` 뒤 거점으로 이동 (사용자 확인 필요)
- [x] 3지선다·교체 팝업·지도가 떠 있을 때 죽어도 화면이 정리되고 게임이 멈춘 채 남지 않는다 (사용자 확인 필요)
- [x] 거점에 도착하면 결과창이 한 번 뜨고, 닫기 버튼·Esc로 닫으면 다시 뜨지 않는다 (사용자 확인 필요)

## 에디터에서 해야 할 일
- (Codex는 만들지 않는다. Claude가 통합 때) `WBP_Town_Report`(`UExpeditionReportWdgt`, `ItemEntryClass` = `WBP_Town_ItemEntry`), 쓰러짐 안내 `WBP_HUD_DeathNotice`(일반 UserWidget), `PC_Player.DeathNoticeClass`, `PC_Player_Town.ReportWidgetClass`, 테스트 017

## 완료 보고

- 프로젝트 파일 재생성 성공 (UE 5.8.4, T031 전용 워크트리의 RA.sln 생성)
- RAEditor Win64 Development 최종 빌드 성공. NarshaMCP 의존성 선언 경고는 두 단계에서 출력됐다.
- 변경한 파일
  - `RA/Source/RA/Private/Player/PlayerChar.cpp`
  - `RA/Source/RA/Private/Framework/RAPC.cpp`
  - `RA/Source/RA/Private/Widget/ExpeditionReportWdgt.cpp`
  - `Docs/Tasks/T031-death-report-ui-code.md`
- 동작 설명
  1. 체력이 0이 되면 `ACombatChar`가 `State.Dead`를 붙인 뒤 `APlayerChar::HandleDeath`를 호출한다. 플레이어 캐릭터는 활성 어빌리티를 취소하고 즉시 멈춘다.
  2. `ARAPC::HandlePawnDied`가 이동·전투·조사·지도·퀵슬롯·Esc 입력을 차단한다. 열린 창과 상호작용 안내를 닫고, 일시정지를 풀고, 설정된 쓰러짐 안내를 띄운다. 이어서 `OnPlayerDied`가 BP 연출을 시작한다.
  3. `UExpeditionDS::RescueDelay` 뒤 `StartRescue`가 `FinishExpedition(this, false)`를 호출해 사망 정산과 거점 이동을 요청한다. 지연이 0이면 다음 틱에 호출한다.
  4. 거점 컨트롤러는 `BeginPlay`에서 남아 있는 정산 결과를 찾고 결과창을 연다. `UExpeditionReportWdgt`는 귀환·구출 유형과 회수·소실 아이템, 제작식 해금, 룬 해금률, 지도·장비 소실, 구출용 무기 지급을 표시한다.
  5. 결과창이 열린 동안 게임플레이 입력과 상호작용 안내가 막힌다. 닫기 버튼이나 Esc를 누르면 결과창을 내리고 `ClearLastReport`로 결과를 소비한 뒤 기존 입력 모드를 복구한다.
- 조정 위치
  - 프로젝트 설정 **Game > Expedition**의 `RescueDelay`에서 구출 대기 시간을 지정한다.
  - `PC_Player.DeathNoticeClass`에 `WBP_HUD_DeathNotice`, `PC_Player_Town.ReportWidgetClass`에 `WBP_Town_Report`를 지정한다. 두 화면의 뷰포트 순서는 각 컨트롤러의 `FacilityWidgetZOrder`를 재사용한다.
  - `WBP_Town_Report` 클래스 기본값의 **Report > Text**에서 `RecipeUnlockFormat`, `RuneProgressLineFormat`, `RuneUnlockedLineFormat`, `EquipmentLostLineFormat`, `RunesLostLineFormat`을 편집한다. 라벨과 안내는 WBP에서 편집한다.
- 테스트 폴더 `RA/Content/RA/Test/017_Settlement`
  - 통합 예정 에셋은 `Lvl_Test_Settlement`, `GM_Test_Settlement`, `WBP_Town_Report`, `WBP_HUD_DeathNotice`다. 결과 아이템 행에는 기존 `WBP_Town_ItemEntry`를 재사용한다.
  - 사용자 PIE에서 던전 체력을 0으로 만들어 입력 정지, 안내 표시, 지연 후 거점 이동을 확인한다. 지도, 인벤토리 교체 팝업, 룬 3지선다를 열었을 때도 각각 반복한다. 룬 3지선다는 빈 소켓이 있는 경우와 가득 찬 경우를 모두 확인한다.
  - 귀환과 구출 후 각각 결과의 표시 내용과 입력 차단을 확인한다. 닫기 버튼과 Esc를 각각 시험해 조작이 돌아오고 같은 결과가 다시 뜨지 않는지 확인한다.
- Architecture.md 반영 사항은 M2-6 표와 클래스 설명에 이미 설계가 있다. 통합 시 사망·결과창 본문 완료 상태와 룬 선택 취소 거절 시의 정리 흐름을 반영한다.
- 제한 및 남은 작업
  - 기존 룬 선택 취소는 임시 소켓이 가득 찼을 때만 승인한다. 빈 소켓이 있으면 사망 처리에서 화면을 즉시 닫고 일시정지를 해제하며, 남은 요청은 던전 월드 종료 시 서브시스템에서 정리한다.
  - 전체 흐름 검증에는 T030 정산 본문과 위젯 에셋 연결이 필요하다. 테스트 017은 Claude가 통합하고 PIE는 사용자가 확인한다.
