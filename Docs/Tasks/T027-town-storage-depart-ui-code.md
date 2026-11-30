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
- [x] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [x] 위젯이 `OnTownStateChanged`에서만 갱신된다(틱 없음)
- [x] `UTownSubsys` T026 본문 없이 빌드 성공. 기본 설정의 빈 아이템·준비물 목록과 안내 표시 분기 확인(코드 검토)
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- (Claude) WBP: `WBP_Town_HUD`, `WBP_Town_Storage`, `WBP_Town_EquipArmor`(UTownEquipWdgt, ArmorList만), `WBP_Town_StorageRune`, `WBP_Town_ItemGrid`, `WBP_Town_ItemEntry`, `WBP_Town_StoredMapList`, `WBP_Town_Depart`. 위젯 이름은 헤더의 `BindWidget` 이름과 같게.

## 완료 보고 (수행자가 작성)

- 변경한 파일
  - `RA/Source/RA/Private/Widget/`의 `TownHUDWdgt.cpp`, `TownStorageWdgt.cpp`, `TownStorageRuneWdgt.cpp`, `TownItemGridWdgt.cpp`, `TownItemEntryWdgt.cpp`, `TownStoredMapListWdgt.cpp`, `TownDepartWdgt.cpp`.
  - `TownEquipWdgt.cpp`는 방어구 전용 WBP에서 `WeaponList`·`SocketContainer`가 비어 있어도 기존 `SyncTownWidgets`가 빈 컨테이너를 건너뛰는 것을 확인했다.
- 동작 설명
  1. 거점에 들어오면 `UTownHUDWdgt`가 골드를 표시한다. 귀환 뒤 정산할 지도가 있으면 평가 내역과 판매·보관 버튼을 표시한다. 보관 한도에 도달하면 보관 버튼을 잠그고 안내를 띄운다.
  2. 창고 시설에서 E를 누르면 `UTownStorageWdgt`가 `InitialTab`을 연다. 탭 버튼을 누르면 `TabSwitcher`가 해당 화면을 표시하고 선택 버튼을 비활성화한다. 룬 탭은 보유·해금 목록을 읽기 전용으로 보여 준다.
  3. `UTownItemGridWdgt`는 `Source`와 `CategoryFilter`를 적용한다. 줄은 원본 목록 인덱스를 보존하며, 판매·챙기기·빼기 버튼은 `UTownSubsys`의 해당 메서드에 한 개씩 요청한다. 보관 지도는 기존 지도 항목에서 판매하거나 그 지도로 출정한다.
  4. 출정 시설은 `UExpeditionDS`의 던전마다 새 지도 출정 항목을 채운다. `UTownDepartWdgt`는 준비 칸 사용량·한도와 정산 대기 안내를 표시하고, 대기 중에는 출정 버튼을 잠근다.
  5. 처음 화면을 열거나 상점 데이터를 연결할 때 값을 채운다. 이후 거점 자산 변경은 `UExpeditionSubsys::OnTownStateChanged`로 받아 갱신한다. 룬·아이템·지도 항목은 기존 인스턴스를 다시 쓰고 목록 길이가 달라질 때 필요한 만큼 만들거나 제거한다.
- 조정 위치
  - WBP의 문구·배치와 `PendingFormat`, `CountFormat`, `PriceFormat`, 버튼 라벨, `InitialTab` 및 각 목록의 항목 클래스를 설정한다. 재료·부산물 탭의 `CategoryFilter`는 `Material`·`Byproduct`로 설정한다.
  - 프로젝트 설정의 Expedition에서 `ExpeditionDungeons`와 `MaxStoredMaps`를 설정한다. 준비 칸 한도는 T026의 `UTownSubsys::GetLoadoutCapacity`를 표시한다.
- 테스트 폴더
  - 예정 경로 `Content/RA/Test/016_TownEconomy`. Claude 통합 시 `Lvl_Test_TownEconomy`와 `GM_Test_TownEconomy`를 만들고, `BP_PlayerChar`, 기존 `WBP_Town_Equip`, `WBP_Rune_SocketSlot`과 지도·출정 항목 WBP를 재사용한다. 위 에디터 작업의 신규 WBP와 거점 PC·시설을 연결한다.
  - 사용자 확인 절차
    1. 거점에서 골드를 확인하고 창고에 다가가 E를 누른다. 다섯 탭이 차례로 열리며 방어구 탭이 무기 UI 없이 동작하고, 룬 탭에서 보유·해금 룬을 눌러도 선택되지 않아야 한다.
    2. 출정 화면에서 챙기기·빼기를 누른다. T026 통합 후 소비 아이템 수량과 준비 칸 표시가 즉시 갱신되어야 한다. 상점 판매를 연결해 개당 판매가와 골드·수량 변화도 확인한다.
    3. 출정 후 귀환해 정산 대기를 만든다. 판매하면 골드가 늘고, 보관하면 창고 지도 목록에 추가되어야 한다. 보관함이 꽉 찼을 때는 보관 버튼이 잠기고, 정산 후에는 새 지도와 보관 지도로 출정할 수 있어야 한다.
- Architecture.md에 반영할 내용
  - 기존 M2-3 구조에 구현한 책임이 이미 기재되어 있다. T027 통합 시 본문 구현 상태와 T026 의존 범위를 반영한다.
- 검증 결과
  - Visual Studio 프로젝트 파일 재생성 성공(UE 5.8.4, `RA.uproject` 대상 `UnrealBuildTool -ProjectFiles`, `RA.sln`·`RA.slnx` 생성).
  - `RAEditor Win64 Development` 빌드 성공(T026 스텁 상태, UBT `Result: Succeeded`). VS 2022의 .NET 10 C# 프로젝트 지원 및 NarshaMCP 플러그인 의존성 경고가 있었다.
- 남은 문제
  - T026 경제 본문과 Claude의 WBP·테스트 레벨 연결 후 사용자 PIE 확인이 필요하다.
  - `ItemDefinitionDA.h`의 부산물 분류·`SellPrice` 주석에는 종전 자동 판매 규칙이 남아 있다. 현재 README 6.2~6.3과 M2-3 설계에 따른 판매 UI를 구현했다.
