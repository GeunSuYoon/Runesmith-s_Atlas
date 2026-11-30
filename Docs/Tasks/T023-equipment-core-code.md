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
- [x] `Generate Visual Studio project files` 후 `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 결과를 각각 보고)
- [x] 수치가 하드코딩되지 않음 (소켓 수·소실 확률은 등급 테이블, 대시는 무기 데이터)
- [x] 출정 없이 Play한 기존 테스트 레벨(001~014)은 동작이 바뀌지 않는다(`bApplyTestLoadout` 기본 false → 아무것도 안 함) — 사용자 확인 완료(2026-11-30)
- [x] 거점에서 출정하면 장착 무기의 영구 룬이 `BaseRunes`, 임시 소켓 수가 `MaxSockets - 영구 룬 수`가 된다(로그 `[Equipment]`로 확인) — 사용자 확인 완료(2026-11-30)
- [x] 동작 확인(PIE)은 사용자 확인 필요로 남겼다

## 에디터에서 해야 할 일
- Claude 통합 시 Grade.csv를 DT_Equipment_Grade로 가져오고 프로젝트 설정의 GradeTable과 시작 지급 장비·룬을 채운다.
- DA_Weapon_Spear의 3타에 대시 거리·시간을 넣고, 가죽·판금 방어구 정의에 등급별 지속 GE·태그·칸 보너스를 연결한다.
- 아래 보고의 테스트 폴더를 만들고 사용자에게 PIE 확인 절차를 전달한다.

## 완료 보고 (수행자가 작성)

### 변경한 파일

- 등급과 방어구 정의를 조회하는 Data/EquipmentDS.cpp, Data/ArmorDefinitionDA.cpp
- 새 게임 지급, 거점 장착·룬 교체, 출정 장비 사본을 처리하는 Subsystem/ExpeditionSubsys.cpp
- 출정 장비와 방어구 효과를 적용하는 Component/EquipmentComp.cpp
- 타별 대시를 적용하는 GAS/Ability/ComboAttackGA.cpp와 대시 태스크를 추적하는 private 멤버를 추가한 ComboAttackGA.h
- T023 요청서의 완료 기준과 완료 보고

### 동작 설명

1. 새 게임을 처음 초기화하면 UExpeditionSubsys가 UEquipmentDS의 시작 무기·방어구·룬을 지급한다. 비어 있는 장비 Guid를 생성하고 첫 무기와 첫 방어구를 장착한다.
2. 거점에서 장비와 영구 룬을 바꿀 수 있다. 룬 교체는 대상 칸과 보유 룬을 확인한 뒤 기존 룬을 보관함에 돌려준다. 등급 데이터 변경으로 배열을 줄여야 하면 잘려 나갈 칸의 룬도 보관함에 돌려준다.
3. 새 지도와 보관 지도 출정 모두 장착 무기·방어구를 FExpeditionLaunch에 복사한다. 던전에서 UEquipmentComp가 무기 정의와 영구 룬을 불러오고, 적용된 영구 룬 수를 등급 총 소켓 수에서 빼 임시 소켓 한도를 설정한다. 기본 설정으로 테스트 레벨을 직접 Play하면 기존 블루프린트 장비와 룬을 사용한다.
4. 방어구는 자기 등급 또는 조회 가능한 하위 등급 중 가장 높은 효과를 적용한다. 지속 GE, 루스 태그, 배낭·안전 주머니 보너스는 장비를 다시 적용하거나 컴포넌트가 종료될 때 제거된다.
5. 첫 타와 예약된 다음 타가 시작될 때 UComboAttackGA가 해당 타의 조준 방향으로 대시한다. 양수 거리·시간이 설정된 타에 회피와 같은 루트 모션 우선순위와 종료 속도 제한을 적용한다. 회피로 콤보가 취소되면 대시 태스크도 종료된다.

등급 수치와 시작 지급은 프로젝트 설정 **Game → Equipment**의 GradeTable·StartingWeapons·StartingArmors·StartingRunes에서 조정한다. 대시 값은 무기 정의의 Steps → DashDistance·DashDuration에 둔다. 방어구는 GradeEffects에 지속 GE·태그·추가 칸을 연결한다. 누락된 등급 행은 FEquipmentGradeRow 기본값을 사용하며, 무기 정의를 불러오지 못하면 캐릭터의 무기 정의를 유지하고 경고를 출력한다.

### 빌드 검증

- UE 5.8.4에서 Visual Studio 프로젝트 파일 재생성 성공. RA.sln과 RA.slnx가 생성됐다. Visual Studio 2022의 .NET 10 C# 프로젝트 지원 경고가 출력됐다.
- RAEditor / Win64 / Development 빌드 성공. NarshaMCP의 플러그인 의존성 경고가 출력됐다.

### 테스트 폴더와 에디터 통합

- 새 에셋 생성 및 PIE 실행 없음. Claude 통합 시 **Content/RA/Test/015_EquipmentCore/**에 Lvl_Test_EquipmentCore와 GM_Test_EquipmentCore를 만든다. 장비를 직접 주입하는 검증용 Pawn이 필요하면 BP_Test_EquipmentCore_Player를 새로 만든다.
- 거점 출정 검증에는 기존 **006_ExpeditionLoop**의 Lvl_Test_ExpeditionLoop와 GM_Test_ExpeditionLoop를 그대로 사용할 수 있다. 등급 CSV를 DT_Equipment_Grade로 가져오고 UEquipmentDS 및 창·방어구 정의를 연결한 뒤 확인한다.
- **사용자 PIE 확인 필요**
  - 001~014에서 출정 없이 직접 Play했을 때 기존 캐릭터 장비·룬과 무제한 임시 소켓으로 플레이되는지 확인한다.
  - 일반 무기의 영구 칸에 룬 1개를 끼우고 새 지도와 보관 지도 양쪽으로 출정한다. 두 경우 모두 던전의 [Equipment] 로그에서 MaxSockets=2, BaseRunes=1, TempSocketCapacity=1을 확인한다.
  - 가죽 방어구를 입고 출정하면 등급 데이터만큼 추가 칸이 생기고, 벗은 뒤 재출정하면 기본 칸 수로 돌아오는지 확인한다. 판금은 해당 등급의 GE와 경직 저항 태그를 확인한다.
  - 창은 1·2타 후 다른 방향을 조준해 3타를 예약한다. 3타 시작과 함께 예약 방향으로 짧게 움직이고, 대시 중 회피하면 콤보 대시가 끊겨야 한다. 망치는 기존 콤보 속도와 이동 동작을 확인한다.

### Architecture.md에 반영할 내용

기존 M2-2 결정과 같은 구조를 사용한다. Claude 통합 시 T023 본문 구현 상태, 방어구 효과의 하위 등급 조회, 콤보 종료 시 대시 태스크 정리를 클래스별 설명에 반영할 수 있다.

### 남은 문제

등급 테이블·시작 지급 장비 설정과 창·방어구 에셋은 에디터 통합이 필요하다. 사망 시 장비 소실 처리는 M2-6 범위다.

## 통합 검토 (Claude, 2026-11-30)
- 수정 범위: 요청서 "수정 가능한 파일" 안(`ComboAttackGA.h`는 private 멤버 추가만). 예외 수정 커밋 없음.
- 검토 결과: 헤더 계약과 본문이 맞다. 임시 소켓 수 = max(0, 등급 `MaxSockets` − 낀 영구 룬 수), 새 게임 지급·`SetWeaponRune`(칸 수 조정, 기존 룬 반환)·출정 사본 모두 계약대로. 망치는 모든 타 `DashDistance` 0이라 대시 경로를 타지 않는다.
- 통합 때 바꾼 것: 방어구 GE를 레벨 1 대신 **레벨 = 인스턴스 등급 번호(1~5)**로 건다(`EquipmentComp.cpp`, 헤더 주석 `EquipmentComp.h`·`ArmorDefinitionDA.h`). 레벨 1로는 CT의 등급 열을 고를 수 없어 등급마다 GE를 따로 만들어야 했기 때문이다.
- 에셋: `DT_Equipment_Grade`, `UEquipmentDS` 설정(`DefaultGame.ini`), `CT_Armor_Stat`, `DA_Armor_Leather`·`DA_Armor_Plate`와 GE 3개, `DA_Weapon_Spear`. 테스트 폴더는 `Content/RA/Test/015_WeaponSocket/`(T024와 함께).
- 빌드: 머지 후·수정 후 각각 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공.
