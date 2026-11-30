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
- [ ] `Generate Visual Studio project files` 후 `RAEditor Win64 Development` 빌드 성공 (결과를 각각 보고)
- [ ] 문구 하드코딩 없음 (C++ 기본값 `FText`는 `EditDefaultsOnly`만)
- [ ] 소켓이 남아 있을 때 3지선다는 예전과 똑같이 바로 확정된다
- [ ] 동작 확인(PIE)은 사용자 확인 필요로 남긴다

## 에디터에서 해야 할 일
- (적기만 한다. Claude가 통합하면서 만든다)

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
