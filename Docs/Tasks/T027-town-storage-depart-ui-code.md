# T027 거점 HUD·창고·출정 화면 본문
- 마일스톤: M2-3
- 담당: Codex
- 브랜치: feat-town-storage-ui-code (main에 `feat-m2-3-structure`가 머지된 뒤 그 위에서)
- 먼저 읽을 것: README.md 6.1, Docs/Rules/Architecture.md "거점 경제: 걸어 다니는 거점 + 시설 상호작용"·"UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신"

## 구조 (Claude가 미리 만든 파일)
- `Widget/TownHUDWdgt.h/.cpp`, `Widget/TownStorageWdgt.h/.cpp`, `Widget/TownStorageRuneWdgt.h/.cpp`, `Widget/TownItemGridWdgt.h/.cpp`, `Widget/TownItemEntryWdgt.h/.cpp`, `Widget/TownStoredMapListWdgt.h/.cpp`, `Widget/TownDepartWdgt.h/.cpp` (경로 앞부분 `RA/Source/RA/Public|Private/`)
- 기반(구현됨, 수정 금지): `Widget/TownFacilityWdgt.h/.cpp`(시설 화면 기반: `OnFacilitySet`·`RefreshFacility`만 덮어쓴다, 구독은 기반이 한다), `Subsystem/TownSubsys.h`(API, 본문은 T026)
- 참고: `UTownScreenWdgt`(정산 대기·보관 지도 목록·출정 항목 코드를 옮겨 쓰기 좋다), `UTownEquipWdgt.cpp`의 `SyncTownWidgets`(줄 위젯 재사용 방식)

## 할 일
헤더 주석의 "동작 계약"대로 `// ---- 아래 본문은 T027` 아래 본문을 채운다. 선언·시그니처는 바꾸지 않는다.
- `UTownHUDWdgt`: 골드·정산 대기(판매·보관 버튼·보관함 가득 안내). 문구 `PendingFormat` 인자는 `UTownScreenWdgt`와 같다.
- `UTownStorageWdgt`: 탭 버튼 → `SelectTab` → `TabSwitcher`.
- `UTownStorageRuneWdgt`: 보유 영구 룬·해금 룬 칸(`URuneSocketSlotWdgt`, `ERuneSocketState::Owned`, 클릭 불가).
- `UTownItemGridWdgt`·`UTownItemEntryWdgt`: `Source`·`Action`·`CategoryFilter` 인스턴스 설정대로 목록과 버튼 → `UTownSubsys` 호출.
- `UTownStoredMapListWdgt`: 보관 지도 목록(항목 `UTownStoredMapEntryWdgt` 재사용).
- `UTownDepartWdgt`: 출정 항목(`UTownDepartEntryWdgt`)·준비 칸 수/최대·정산 대기 안내.
- `UTownEquipWdgt.cpp`: 위젯이 모두 `BindWidgetOptional`이 되었으므로(구조 브랜치에서 헤더 변경) `WeaponList`·`SocketContainer`가 없는 WBP(방어구 탭)에서도 null 접근 없이 동작하는지 확인하고 필요하면 null 검사만 더한다.
- 줄·칸 위젯은 다시 쓰고 수가 바뀔 때만 만들거나 지운다. 라벨 문구는 WBP에 두고 C++는 값만 채운다. `Tick`·`NativePaint` 금지.

## 수정 가능한 파일
- `RA/Source/RA/Private/Widget/TownHUDWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownStorageWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownStorageRuneWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownItemGridWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownItemEntryWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownStoredMapListWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownDepartWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownEquipWdgt.cpp` (null 검사만)

## 데이터
- 없음. 문구 형식은 각 클래스 `EditDefaultsOnly` FText 기본값.

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 위젯이 `OnTownStateChanged`에서만 갱신된다(틱 없음)
- [ ] `UTownSubsys` 본문(T026)이 없어도 빌드되고 빈 목록으로 뜬다
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- (Claude) WBP: `WBP_Town_HUD`, `WBP_Town_Storage`, `WBP_Town_EquipArmor`(UTownEquipWdgt, ArmorList만), `WBP_Town_StorageRune`, `WBP_Town_ItemGrid`, `WBP_Town_ItemEntry`, `WBP_Town_StoredMapList`, `WBP_Town_Depart`. 위젯 이름은 헤더의 `BindWidget` 이름과 같게.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
