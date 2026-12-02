# T030 귀환·구출 정산과 자동 저장 본문
- 마일스톤: M2-6
- 담당: Codex
- 브랜치: feat-m2-6-settlement
- 먼저 읽을 것: README.md 5장(룬 해금), 6.3(귀환·사망 정산 표, 소프트락 방지), 7.3 "저장 시점", Docs/Rules/Architecture.md "귀환·구출 정산과 저장 (M2-6)"·"거점 경제 (M2-3)"·"장비 인스턴스와 룬 소켓 (M2-2)"

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Subsystem/ExpeditionSubsys.h` — `FinishExpedition`(순서 주석 갱신), `HasLastReport`·`GetLastReport`·`ClearLastReport`, `RestoreSavedState`, private `SettleReturn`·`SettleRescue`·`RollEquipmentLoss`·`EnsureWeaponAfterLoss`·`LastReport`
- `RA/Source/RA/Public/Subsystem/TownSubsys.h` — `GetRuneUnlockProgress`·`GetRuneProgressPerReturn`·`AddRuneUnlockProgress`
- `RA/Source/RA/Public/Subsystem/SaveSubsys.h` / `Private/Subsystem/SaveSubsys.cpp` — `USaveSubsys`(빈 본문)
- `RA/Source/RA/Public/Save/RASG.h` / `Private/Save/RASG.cpp` — `URASG`(완성, 로직 없음)
- `RA/Source/RA/Public/Data/ExpeditionData.h` — `FTownState::RuneUnlockProgress`, `FRuneUnlockChange`, `FExpeditionReport`
- `RA/Source/RA/Public/Data/RuneUnlockRow.h` — `FRuneUnlockRow`
- `RA/Source/RA/Public/Data/TownDS.h`(`RuneUnlockTable`), `EquipmentDS.h`(`RescueWeapon`), `ExpeditionDS.h`(`RescueDelay`·`SaveSlotName`·`SaveUserIndex`·`bUseSaveInEditor`)
- 선언·시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `UExpeditionSubsys::FinishExpedition` 본문을 헤더의 순서대로 고친다.
   - 폰에서 먼저 모은다: `UInventoryComp::GetSnapshot`, `URuneCombatComp::GetRunTempRunes()`의 각 룬 `GetPrimaryAssetId()`(같은 룬이 여러 개면 여러 번), `ActiveLaunch`의 `Weapon`·`Armor`·`CarriedMap`·`Dungeon` 사본. 그 뒤 `ClearRunTempRunes`.
   - 지도 소실 여부 = `!bSurvived && (사본 Dungeon이 비어 있지 않음 || CarriedMap.IsValid())`. 출정 없이 테스트 레벨에서 죽었으면 `UDungeonSubsys::HasDungeon()`도 지도 소실로 친다.
   - `ActiveLaunch = {}`를 정산보다 먼저 한다(저장이 거점 상태를 보게).
   - 생존: 기존 `PendingResult` 만들기 + `SettleReturn`. 사망: `PendingResult = {}` + `SettleRescue`.
   - `// M2-6: SafePouch 보존` 같은 옛 주석은 지운다.
2. `SettleReturn`·`SettleRescue`·`RollEquipmentLoss`·`EnsureWeaponAfterLoss`·`RestoreSavedState`를 헤더 계약대로 구현한다.
   - 아이템 합치기(같은 ItemId 한 줄)는 cpp 익명 네임스페이스 함수로 둔다.
   - 창고 넣기는 반드시 `UTownSubsys::AddTownItems`(제작서 해금 경로), 해금률은 `UTownSubsys::AddRuneUnlockProgress`를 쓴다. `UTownSubsys`는 `GetGameInstance()->GetSubsystem<UTownSubsys>()`.
   - 장비를 지우거나 장착을 바꾼 뒤의 `OnTownStateChanged`는 FinishExpedition 끝에서 한 번 보내면 된다(AddTownItems 등이 보내는 것은 그대로 둔다).
   - 로그 `LogExpedition`: 정산 요약 한 줄(생존 여부, 회수 줄 수, 잃은 줄 수, 해금률 변화 수, 잃은 무기/방어구, 망치 지급).
3. `UTownSubsys` 해금률 함수 3개를 헤더 계약대로 구현한다. 테이블은 `GetDefault<UTownDS>()->RuneUnlockTable.LoadSynchronous()`, 행은 `FindRow<FRuneUnlockRow>(RuneId.PrimaryAssetName, ...)`. 행이 없을 때의 경고는 룬마다 한 번만(cpp의 static `TSet`) 남긴다. 멤버는 추가하지 않는다.
4. `USaveSubsys` 전체를 헤더 계약대로 구현한다(`UGameplayStatics::DoesSaveGameExist`·`LoadGameFromSlot`·`SaveGameToSlot`·`DeleteGameInSlot`, `FTSTicker::GetCoreTicker().AddTicker`).
   - 콘솔 명령 `RA.SaveDelete`·`RA.SaveNow`는 `#if !UE_BUILD_SHIPPING` 안의 `FAutoConsoleCommandWithWorld`로 두고, 월드의 게임 인스턴스에서 `USaveSubsys`를 찾아 부른다.
   - 에디터 판정: `GIsEditor`면 `GetDefault<UExpeditionDS>()->bUseSaveInEditor`일 때만 저장을 쓴다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Subsystem/ExpeditionSubsys.cpp`
- `RA/Source/RA/Private/Subsystem/TownSubsys.cpp`
- `RA/Source/RA/Private/Subsystem/SaveSubsys.cpp`

## 데이터
- `DT_Rune_Unlock`(← `Content/RA/Data/Rune/Unlock.csv`, T032 Gemini)는 아직 없다. 없으면 증가량 0이라 해금률이 쌓이지 않는 것이 정상이다.
- `UEquipmentDS::RescueWeapon`은 `DefaultGame.ini`에 일반 망치로 이미 넣었다.

## 완료 기준
- [x] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [x] 수치가 하드코딩되지 않고 에디터에서 수정 가능 (소실 확률 = 등급 CSV, 해금률 = 룬 해금 CSV, 구출 무기·저장 슬롯 = 프로젝트 설정)
- [x] 코드에 던전·무기·룬·아이템 이름이 없다
- [ ] 테스트 폴더 `Content/RA/Test/017_Settlement`에서 동작 확인 (Claude가 통합하며 만든다, 사용자 확인 필요)
- [ ] 무사 귀환: 배낭·안전 주머니·퀵슬롯이 창고 `TownItems`로 들어가고 제작서는 해금된다
- [ ] 무사 귀환: 끼고 있던 임시 룬 개수만큼 해금률이 오르고, 1에 닿으면 `UnlockedRunes`에 들어간다
- [ ] 사망: 안전 주머니만 창고로, 지도 소실, 무기·방어구 개별 소실 판정, 무기 소실 시 영구 룬도 사라짐, 무기 0개면 망치 지급
- [ ] 저장: 거점 변경마다 저장되고 다시 실행하면 불러온다. 출정 중에는 저장하지 않는다

## 에디터에서 해야 할 일
- (Codex는 만들지 않는다. Claude가 통합 때) 테스트 017 구성, `UTownDS::RuneUnlockTable` = `DT_Rune_Unlock` 지정, 시험 지급 끄기(사용자 결정)

## 완료 보고 (수행자가 작성)

### 변경 파일

- ExpeditionSubsys.cpp: 귀환·구출 정산, 결과 보관, 저장 상태 복원.
- TownSubsys.cpp: 룬 해금률 조회·누적과 영구 해금. 직접 해금과 귀환 해금이 같은 갱신 함수를 사용해, 한 번의 귀환에서 여러 룬이 해금되어도 해금률 변경 알림을 한 번 보낸다.
- SaveSubsys.cpp: 슬롯 불러오기, 거점 변경 자동 저장, 개발용 저장 콘솔 명령.

### 동작 설명

1. 귀환 지점·긴급 귀환 부적 또는 T031의 사망 구출 흐름이 FinishExpedition을 호출한다.
2. 배낭·안전 주머니·퀵슬롯의 스냅샷과 장착 중인 임시 룬 ID, 출정 장비와 지도 사본을 수집한 후 임시 룬을 비운다. 귀환 지도는 판매·보관 대기로 기록하고, 구출 시에는 소실로 처리한다. 정산 전에 출정 상태를 해제한다.
3. 무사 귀환하면 세 구역의 아이템을 창고에 합치고 제작서를 해금한다. 같은 임시 룬은 장착 수만큼 해금률이 쌓이며 100%에 도달하면 영구 해금된다.
4. 구출되면 안전 주머니의 아이템만 회수한다. 출정 무기와 방어구는 등급별로 각각 판정한다. 무기가 소실되면 소켓의 영구 룬도 소실된다. 남은 첫 무기를 장착하며, 보유 무기가 비면 구출 무기를 지급해 장착한다.
5. 정산 결과를 LastReport에 보관한 뒤 거점으로 이동한다. USaveSubsys는 거점 상태와 판매·보관 대기 지도를 변경 순간에 복사해 다음 틱에 한 번 저장한다. 게임을 다시 실행하면 슬롯을 불러온다. 출정 중 종료하면 직전 거점 스냅샷에서 재개한다.

- 조정 위치는 UEquipmentDS의 GradeTable(LossChance)·RescueWeapon, UTownDS의 RuneUnlockTable(ProgressPerReturn), UExpeditionDS의 SaveSlotName·SaveUserIndex·bUseSaveInEditor다.
- DT_Rune_Unlock 연결 전에는 해금률 증가량이 0이다. 결과창과 구출 사망에서의 자동 호출은 T031 통합 후 확인할 수 있다.

### 검증

- 프로젝트 파일 재생성: UE 5.8.4 UBT ProjectFiles 성공. RA.sln과 RA.slnx 생성 확인.
- RAEditor 빌드: Win64 Development 성공. T030 구현 파일 세 개를 각각 컴파일하고 UnrealEditor-RA.dll 링크를 확인했다. 기존 RAPC.cpp의 ScreenPos 초기화 관련 C4701 경고 및 NarshaMCP 플러그인 의존성 경고가 있었다.
- PIE: 테스트 017 구성과 데이터·위젯 연결 후 사용자 확인 필요.

### 테스트 폴더

**통합 결과 (Claude, 2026-12-02, `feat-m2-6-integrate`)**
- 경로 `Content/RA/Test/017_Settlement/`. 새로 만듦: `Lvl_Test_Settlement`(`Lvl_Town` 복제, GameMode Override = `GM_Test_Settlement`), `GM_Test_Settlement`(`GM_Town` 복제). 재사용: `BP_PlayerChar`, `PC_Player_Town`(거점), `PC_Player`(던전), 거점 시설 BP, `Lvl_OldMine`, `Lvl_Town`(귀환 레벨).
- 함께 만든 에셋: `DT_Rune_Unlock`, `WBP_Town_Report`, `WBP_HUD_DeathNotice`. 설정: `UTownDS::RuneUnlockTable` 지정, `bGrantTestItems`·`bGrantTestEquipment` = false(사용자 결정).
- 확인 방법 (사용자 PIE):
  1. 무사 귀환: `Lvl_Test_Settlement` Play → 출정 게시판에서 옛 광산 출정 → 룬 성소에서 임시 룬을 끼우고 부산물을 주움 → 1층 입구 귀환 지점에서 E. 기대: 거점(`Lvl_Town`)에 도착하면 "무사 귀환" 결과창에 창고에 넣은 아이템 목록과 룬 해금률(예: 수호 0% → 35%)이 보이고, 닫기/Esc 뒤 창고 [재료·부산물] 탭에 아이템이 있다.
  2. 구출 사망: 다시 출정해 적에게 쓰러짐. 기대: 입력이 멈추고 "쓰러졌습니다" 안내 → 3초 뒤 거점, "구출되었습니다" 결과창에 잃은 아이템·"이번 지도를 잃었습니다"·"장착 장비는 무사합니다"(일반 망치는 소실 0%). 안전 주머니에 넣어 둔 것만 창고에 있다.
  3. 장비 소실: 프로젝트 설정 Game > Equipment > `bGrantTestEquipment`를 잠시 켜고(PIE는 저장을 쓰지 않아 매번 새 게임) 창고에서 희귀 망치·희귀 판금을 장착해 출정 → 사망. 기대: 30% 확률로 각각 잃고 결과창에 표시. 모든 무기를 잃으면 일반 망치 지급 안내. 시험 뒤 다시 끈다.
  4. 저장: 프로젝트 설정 Game > Expedition > `bUseSaveInEditor`를 켜고 거점에서 무엇이든 산 뒤 PIE 종료 → 다시 Play. 기대: 골드·창고가 유지된다(`RA/Saved/SaveGames/RA_Save.sav`). 콘솔 `RA.SaveDelete` 후 다시 Play하면 새 게임. 시험 뒤 `bUseSaveInEditor`를 끈다.

Claude가 통합할 때 Content/RA/Test/017_Settlement에 Lvl_Test_Settlement와 GM_Test_Settlement를 만든다. 기존 거점·던전 폰, 컨트롤러와 HUD는 시험 조건에 맞으면 재사용한다. 아래 항목은 사용자 PIE 확인이 필요하다.

- 무사 귀환: 같은 아이템을 배낭과 퀵슬롯에 나누고, 안전 주머니에 제작서를 챙기고, 같은 임시 룬을 여러 개 끼운다. 귀환 후 아이템 합산, 제작식 해금, 룬 개수에 따른 해금률과 100%에서 영구 해금을 확인한다.
- 구출: 세 구역에 아이템을 챙기고 무기에 영구 룬을 낀 채 출정해 사망한다. 안전 주머니만 회수되고 지도·배낭·퀵슬롯이 소실되는지 확인한다. 시험용 등급 행의 LossChance를 0과 1로 조정해 장비 판정, 영구 룬 동반 소실, 마지막 무기 소실 시 구출 무기 장착을 확인한다.
- 저장: 시험용 슬롯에 bUseSaveInEditor를 켠다. 거점 창고를 변경하고 다시 실행해 복원을 확인한다. 보관 지도와 준비물을 들고 출정 중 종료한 뒤 다시 실행하면 출발 직전 상태가 복원된다. 귀환 직후 종료한 경우에는 창고 아이템과 정산 대기 지도가 복원된다. RA.SaveDelete 후 거점 상태 변경 없이 다시 실행하면 새 게임 상태에서 시작한다.

### Architecture.md에 반영할 내용

기존 M2-6 정산·저장 설명과 구현 흐름이 일치한다. 통합 후 알려진 제한의 ‘구조만 있다’ 문구를 구현 및 PIE 확인 상태에 맞춰 갱신한다. README 7.3의 저장 시점은 귀환·대장간 중심으로 적혀 있어, 거점 변경마다 저장한다는 M2-6 사용자 결정 및 구현 범위와 차이가 있다.
