# T024 소켓 표시·룬 교체 패널·거점 장착 화면 본문
- 마일스톤: M2-2
- 담당: Codex
- 브랜치: feat-socket-ui (기준: `feat-weapon-socket`)
- 먼저 읽을 것: README.md 4.1·5장, Docs/Rules/Architecture.md "장비 인스턴스와 룬 소켓 (M2-2)" 결정과 "UI" 결정(라벨은 WBP, C++는 값만), `URuneChoiceWdgt`·`UTownScreenWdgt`·`UBackpackWdgt` 항목

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Widget/RuneSocketSlotWdgt.h` / `Private/Widget/RuneSocketSlotWdgt.cpp`
- `RA/Source/RA/Public/Widget/WeaponSocketWdgt.h` / `Private/Widget/WeaponSocketWdgt.cpp`
- `RA/Source/RA/Public/Widget/TownEquipWdgt.h` / `Private/Widget/TownEquipWdgt.cpp`
- `RA/Source/RA/Public/Widget/TownEquipEntryWdgt.h` / `Private/Widget/TownEquipEntryWdgt.cpp`
- `RA/Source/RA/Public/Widget/RuneChoiceWdgt.h` (`SelectChoice`, 교체 패널 위젯과 핸들러) / `Private/Widget/RuneChoiceWdgt.cpp` 끝의 빈 함수
- `RA/Source/RA/Public/Widget/RuneChoiceEntryWdgt.h` (`SetChoiceOwner`·`SetSelectable`) / `Private/Widget/RuneChoiceEntryWdgt.cpp`
- 쓰는 API(T023이 본문을 채운다, 선언은 이미 있다): `UEquipmentComp::GetWeapon`·`GetMaxSockets`·`OnEquipmentChanged`, `UEquipmentDS::FindGrade`, `UExpeditionSubsys::EquipWeapon`·`EquipArmor`·`SetWeaponRune`·`GetTownState`·`OnTownStateChanged`, `UArmorDefinitionDA::Resolve`, `URuneCombatComp::GetBaseRunes`·`GetRunTempRunes`·`OnRuneStacksChanged`, `URuneChoiceSubsys::ConfirmRuneChoiceReplacing`·`CancelRuneChoice`·`IsTempSocketFull`(완성)

선언과 시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `URuneSocketSlotWdgt` 전체 (헤더 계약).
2. `UWeaponSocketWdgt` 전체 (헤더 계약). 폰 = `GetOwningPlayerPawn()`, 컴포넌트는 `FindComponentByClass`.
3. `URuneChoiceWdgt`: `SetRequest`에서 항목마다 `SetChoiceOwner(this)`·`SetSelectable(true)`, 교체 패널 닫기. `SelectChoice`와 교체 패널 핸들러 전부(헤더 계약). 교체 버튼 구독·해제는 `NativeConstruct`/`NativeDestruct`.
4. `URuneChoiceEntryWdgt`: 클릭 → `OwnerChoice->SelectChoice(ChoiceIndex)`(없으면 예전처럼 서브시스템), `SetSelectable`(헤더 계약).
5. `UTownEquipEntryWdgt`·`UTownEquipWdgt` 전체 (헤더 계약). 정의 찾기는 에셋 매니저 `GetPrimaryAssetPath` → `TryLoad`.

## 수정 가능한 파일
- 위 "구조"의 `.cpp` 6개 (`RuneSocketSlotWdgt`·`WeaponSocketWdgt`·`TownEquipWdgt`·`TownEquipEntryWdgt`·`RuneChoiceWdgt`·`RuneChoiceEntryWdgt`)
- 이 요청서의 완료 기준·완료 보고
- T023과 같은 파일을 고치지 않는다(동시에 진행한다).

## 데이터
- WBP(`WBP_Rune_SocketSlot`·`WBP_Weapon_Sockets`·`WBP_Town_Equip`·`WBP_Town_EquipEntry`, `WBP_Rune_Choice` 교체 패널, `WBP_Backpack`·`WBP_Town_Screen` 배치)는 Claude가 에디터에서 만든다. BindWidget 이름은 헤더 그대로 쓴다.

## 완료 기준
- [x] `Generate Visual Studio project files` 후 `RAEditor Win64 Development` 빌드 성공 (결과를 각각 보고)
- [x] 문구 하드코딩 없음 (C++ 기본값 `FText`는 `EditDefaultsOnly`만)
- [x] 소켓이 남아 있을 때 3지선다는 예전과 똑같이 바로 확정된다 (코드 경로 확인, PIE는 사용자 확인 필요)
- [x] 동작 확인(PIE)은 사용자 확인 필요로 남긴다

## 에디터에서 해야 할 일
- `/Game/RA/UI/Rune/WBP_Rune_SocketSlot`, `/Game/RA/UI/Backpack/WBP_Weapon_Sockets`, `/Game/RA/UI/Town/WBP_Town_Equip`와 `WBP_Town_EquipEntry`를 대응하는 C++ 클래스로 만든다. 위젯 이름은 각 헤더의 `BindWidget`과 맞춘다. 클릭용 소켓에는 `SlotButton`을 연결한다.
- `WBP_Backpack`에 `WBP_Weapon_Sockets`, `WBP_Town_Screen`에 `WBP_Town_Equip`을 배치한다. `SlotWidgetClass`와 `SocketSlotClass`에 `WBP_Rune_SocketSlot`, `EntryClass`에 `WBP_Town_EquipEntry`를 지정한다. 디자이너에서 빈 칸 미리보기가 필요하면 `WBP_Weapon_Sockets`의 디자인 타임 `PreConstruct`에서 `Refresh`를 호출한다.
- `/Game/RA/UI/Rune/WBP_Rune_Choice`에 `ReplacePanel`, `ReplaceSlotContainer`, `ReplaceBackButton`, `ReplaceCancelButton`을 연결하고 `ReplaceSlotClass`를 지정한다. 후보와 교체 패널의 고정 문구는 WBP에 입력한다. 임시 소켓 용량이 0인 경우 선택을 취소할 수 있도록 취소 버튼을 패널 안에 둔다.

## 완료 보고 (수행자가 작성)
- 변경한 파일은 `RuneSocketSlotWdgt.cpp`, `WeaponSocketWdgt.cpp`, `RuneChoiceWdgt.cpp`, `RuneChoiceEntryWdgt.cpp`, `TownEquipWdgt.cpp`, `TownEquipEntryWdgt.cpp`와 이 요청서다.
- 프로젝트 파일 재생성은 UE 5.8.4에서 재생성에 성공했다 (`RA.sln`, 종료 코드 0).
- `RAEditor / Win64 / Development` 빌드는 지역 변수 이름 충돌(C4458)을 수정한 뒤 성공했다 (종료 코드 0).
- 동작 설명
  1. 던전에서 Tab으로 배낭을 열면 `UWeaponSocketWdgt`가 장착 무기 이름과 등급을 읽어 영구 룬 → 임시 룬 → 빈 칸 순으로 표시한다. `OnEquipmentChanged`와 `OnRuneStacksChanged`가 같은 목록을 갱신한다.
  2. 후보를 누르면 `URuneChoiceWdgt`가 먼저 `ConfirmRuneChoice`를 호출한다. 빈 임시 소켓이 있으면 확정하고 ARAPC가 화면을 닫는다. 가득 찼으면 교체 패널에 임시 룬만 표시한다.
  3. 교체할 칸을 누르면 `ConfirmRuneChoiceReplacing`이 스택을 갱신한다. 뒤로 가기는 후보 선택을 다시 열고, 취소는 `CancelRuneChoice`로 요청을 해제하여 성소를 남긴다.
  4. 거점에서 장착 버튼은 `EquipWeapon` 또는 `EquipArmor`를 호출한다. 무기 선택 버튼은 영구 소켓 편집 대상을 고른다. 찬 소켓을 클릭하면 룬을 보유 목록으로 돌려보내고 빈 칸을 선택한 후 보유 룬을 클릭하면 그 칸에 끼운다. 선택한 칸에 넣을 수 없으면 첫 빈 영구 칸을 쓴다. 출정 또는 정산 대기 중에는 편집을 비활성화한다.
  5. 칸 수와 등급명·색은 프로젝트 설정 > Game > Equipment의 `GradeTable`에서 읽는다. 무기·방어구·룬의 이름과 아이콘은 정의 에셋에서, 미리보기 칸 수는 `WBP_Weapon_Sockets.PreviewSocketCount`에서, 맨몸 표시 문구는 `WBP_Town_EquipEntry.UnarmoredText`에서 조정한다.
- 테스트 폴더는 `/Game/RA/Test/015_SocketUI`를 제안한다. 통합 시 다음 번호를 다시 확인한다. Claude가 `Lvl_Test_SocketUI`와 `GM_Test_SocketUI`를 만들고 레벨의 GameMode Override를 지정한다. 거점과 출정 연결은 `006_ExpeditionLoop`의 설정, 룬 선택은 `010_RuneChoice`의 설정을 참고하고, 호환되는 본편 Pawn·PC를 재사용한다.
- 사용자 PIE 확인
  1. 거점에서 무기 두 자루와 방어구를 준비한다. 무기를 선택해 빈 영구 칸에 룬을 끼우고 다시 클릭한다. 룬이 보유 목록으로 돌아오는지, 장착 버튼과 편집 대상 선택이 각각 동작하는지, `방어구 없음`으로 벗을 수 있는지 확인한다.
  2. 출정해 Tab을 누른다. 등급의 총 칸 수와 영구·임시·빈 칸 표시를 확인한다. 빈 임시 칸이 있을 때 후보를 고르면 교체 과정 없이 즉시 닫히는지 확인한다.
  3. 임시 칸을 채운 뒤 성소에서 후보를 고른다. 교체 화면에 임시 룬만 표시되는지, 뒤로 가면 후보를 다시 고를 수 있는지, 취소 후 성소를 다시 조사할 수 있는지, 교체 후 Tab에 새 룬이 표시되는지 확인한다.
  4. 귀환 직후 정산 대기 중에는 장비 버튼이 비활성이고 정산 후 다시 활성화되는지 확인한다.
- `Architecture.md`에 반영할 내용은 UI 표의 배낭 소켓·거점 장착 패널 연결과 `URuneChoiceWdgt`·`URuneChoiceEntryWdgt`의 후보 클릭 흐름이다. 기존 후보 항목의 직접 확정 설명에는 부모 위젯이 있는 경우의 교체 분기를 추가한다.
- 남은 검증은 T023의 장비 로직과 에디터 자산을 통합한 뒤의 WBP 컴파일 및 사용자 PIE다.
- 검증 중 NarshaMCP 플러그인의 의존성 선언 경고가 출력됐다. 프로젝트 파일 생성과 최종 빌드는 성공했다.

## 통합 검토 (Claude, 2026-11-30)
- 수정 범위: 요청서의 `.cpp` 6개 안. 예외 수정 커밋 없음.
- 검토 결과: 헤더 계약과 본문이 맞다. `SelectChoice`는 먼저 `ConfirmRuneChoice`를 부르므로 소켓이 남아 있으면 예전처럼 바로 확정된다. 교체 패널이 열린 동안 후보·새로고침 버튼은 비활성, 뒤로 가면 다시 활성. 문구는 모두 WBP, C++ 기본 문구는 `UnarmoredText`(EditDefaultsOnly)뿐.
- 에셋: `WBP_Rune_SocketSlot`, `WBP_Weapon_Sockets`(→ `WBP_Backpack`), `WBP_Town_Equip`·`WBP_Town_EquipEntry`(→ `WBP_Town_Screen`), `WBP_Rune_Choice` 교체 패널. 모두 컴파일 성공.
- 테스트 폴더: `Content/RA/Test/015_WeaponSocket/`(제안한 `015_SocketUI` 대신 T023과 묶음). 거점 장착은 테스트 006 레벨을 그대로 쓴다.
- 사용자 확인 완료(2026-11-30): 테스트 015, 거점 장착·영구 룬 교체, 출정·귀환 장착 유지.
