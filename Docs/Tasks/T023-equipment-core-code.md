# T023 장비 인스턴스·방어구·소켓 수·창 대시 본문
- 마일스톤: M2-2
- 담당: Codex
- 브랜치: feat-equipment-core (기준: `feat-weapon-socket`)
- 먼저 읽을 것: README.md 4.1·4.2·5장·6.3, Docs/Rules/Architecture.md "장비 인스턴스와 룬 소켓 (M2-2)" 결정, `URuneCombatComp`·`UExpeditionSubsys`·`UComboAttackGA` 항목

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/EquipmentData.h` (완성: 등급 enum, 등급 행, 무기·방어구 인스턴스)
- `RA/Source/RA/Public/Data/ArmorDefinitionDA.h` / `Private/Data/ArmorDefinitionDA.cpp` (`FindGradeEffect`·`Resolve` 빈 함수)
- `RA/Source/RA/Public/Data/EquipmentDS.h` / `Private/Data/EquipmentDS.cpp` (`FindGrade` 빈 함수)
- `RA/Source/RA/Public/Component/EquipmentComp.h` / `Private/Component/EquipmentComp.cpp` (전체 빈 함수, `APlayerChar`에 이미 붙어 있음)
- `RA/Source/RA/Public/Subsystem/ExpeditionSubsys.h` "장비·영구 룬" 구역 / `Private/Subsystem/ExpeditionSubsys.cpp` 끝의 빈 함수 5개
- `RA/Source/RA/Public/Data/WeaponDefinitionDA.h` `FWeaponComboStep::DashDistance`·`DashDuration` (필드만 있음)
- 이미 구현된 것(고치지 않는다): `URuneCombatComp::AddRunTempRune`(가득 차면 false)·`ReplaceRunTempRune`·`SetTempRuneCapacity`·`HasFreeTempSocket`, `URuneChoiceSubsys::ConfirmRuneChoiceReplacing`·`CancelRuneChoice`·`IsTempSocketFull`

선언과 시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `UArmorDefinitionDA::FindGradeEffect`·`Resolve` (헤더 계약. `Resolve`는 `UItemDefinitionDA::Resolve`와 같은 방식).
2. `UEquipmentDS::FindGrade` (헤더 계약. 행 이름은 `StaticEnum<EEquipmentGrade>()->GetNameStringByValue((int64)Grade)`).
3. `UExpeditionSubsys`:
   - `Initialize`의 새 게임 초기화(시작 골드를 넣는 `if (!TownState.bInitialized)` 안)에서 `UEquipmentDS`의 시작 무기·방어구·룬을 넣고 장착 Id를 정한다(헤더 계약).
   - `EquipWeapon`·`EquipArmor`·`SetWeaponRune`·`GetEquippedWeapon`·`GetEquippedArmor` (헤더 계약).
   - `StartNewExpedition`·`StartExpeditionWithStoredMap`: `ActiveLaunch.Weapon`·`ActiveLaunch.Armor`에 장착 장비 사본을 넣는다.
4. `UEquipmentComp` 전체 (헤더 계약). 무기 정의 찾기는 `UAssetManager::Get().GetPrimaryAssetPath(Id)` → `TryLoad`. 룬도 같은 방식(`URuneDefinitionDA`).
5. `UComboAttackGA`: 콤보의 각 타가 시작될 때(첫 타 포함, 다음 섹션으로 넘어갈 때) 그 타의 `DashDistance > 0`이면 `FRootMotionSource_ConstantForce`로 조준 방향(캐릭터 정면, 이미 `LockAim`으로 돌려 둔 방향)으로 `DashDistance / DashDuration` 속도, `DashDuration` 동안 민다. 우선순위·끝 처리는 `UDodgeGA`의 루트 모션 사용 방식을 따른다. 대시가 없는 무기(망치)는 동작이 바뀌지 않아야 한다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Data/ArmorDefinitionDA.cpp`
- `RA/Source/RA/Private/Data/EquipmentDS.cpp`
- `RA/Source/RA/Private/Component/EquipmentComp.cpp`
- `RA/Source/RA/Private/Subsystem/ExpeditionSubsys.cpp`
- `RA/Source/RA/Private/GAS/Ability/ComboAttackGA.cpp` (필요하면 `Public/GAS/Ability/ComboAttackGA.h`의 private 멤버 추가만)
- 이 요청서의 완료 기준·완료 보고

## 데이터
- 등급 테이블 `DT_Equipment_Grade`(원본 `Content/RA/Data/Equipment/Grade.csv`)와 `UEquipmentDS` 설정, `DA_Weapon_Spear`, 방어구 DA·GE는 Claude가 에디터에서 만든다. 코드는 테이블·에셋이 없어도 기본값으로 돌아가야 한다(경고 로그만).

## 완료 기준
- [ ] `Generate Visual Studio project files` 후 `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 결과를 각각 보고)
- [ ] 수치가 하드코딩되지 않음 (소켓 수·소실 확률은 등급 테이블, 대시는 무기 데이터)
- [ ] 출정 없이 Play한 기존 테스트 레벨(001~014)은 동작이 바뀌지 않는다(`bApplyTestLoadout` 기본 false → 아무것도 안 함)
- [ ] 거점에서 출정하면 장착 무기의 영구 룬이 `BaseRunes`, 임시 소켓 수가 `MaxSockets - 영구 룬 수`가 된다(로그 `[Equipment]`로 확인)
- [ ] 동작 확인(PIE)은 사용자 확인 필요로 남긴다

## 에디터에서 해야 할 일
- (적기만 한다. Claude가 통합하면서 만든다)

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
