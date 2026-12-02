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
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 수치가 하드코딩되지 않고 에디터에서 수정 가능 (소실 확률 = 등급 CSV, 해금률 = 룬 해금 CSV, 구출 무기·저장 슬롯 = 프로젝트 설정)
- [ ] 코드에 던전·무기·룬·아이템 이름이 없다
- [ ] 테스트 폴더 `Content/RA/Test/017_Settlement`에서 동작 확인 (Claude가 통합하며 만든다, 사용자 확인 필요)
- [ ] 무사 귀환: 배낭·안전 주머니·퀵슬롯이 창고 `TownItems`로 들어가고 제작서는 해금된다
- [ ] 무사 귀환: 끼고 있던 임시 룬 개수만큼 해금률이 오르고, 1에 닿으면 `UnlockedRunes`에 들어간다
- [ ] 사망: 안전 주머니만 창고로, 지도 소실, 무기·방어구 개별 소실 판정, 무기 소실 시 영구 룬도 사라짐, 무기 0개면 망치 지급
- [ ] 저장: 거점 변경마다 저장되고 다시 실행하면 불러온다. 출정 중에는 저장하지 않는다

## 에디터에서 해야 할 일
- (Codex는 만들지 않는다. Claude가 통합 때) 테스트 017 구성, `UTownDS::RuneUnlockTable` = `DT_Rune_Unlock` 지정, 시험 지급 끄기(사용자 결정)

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: (Claude가 통합 때 작성)
- Architecture.md에 반영할 내용:
- 남은 문제:
