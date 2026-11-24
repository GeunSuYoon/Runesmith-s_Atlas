# Architecture

- 클래스 간 상속 구조 및 실제 구현 구조를 정리한 파일이다.

---

## 기술 결정

### GAS 사용 (2026-11-24)

룬, 전투, 상태이상, 체력은 Gameplay Ability System(GAS)으로 구현한다. 아래 구조는 M0-6 구현 전의 초안이며, 구현하면서 실제 클래스 기준으로 갱신한다.

| 항목 | 결정 |
| :--- | :--- |
| ASC 위치 | 플레이어 캐릭터(`APlayerChar`)와 적(`AEnemyChar`)에 직접 둔다. 싱글 플레이라 `PlayerState`로 분리하지 않는다. |
| 속성 | `UStatAttrSet` 하나로 시작한다. (체력, 최대 체력, 방어막, 공격력, 피해 감소, 이동 속도 등) 초깃값은 데이터로 넣는다. |
| 공격 | 무기 3연타는 GA로 만든다. 히트 판정과 다음 타 전환 시점은 몽타주의 애님 노티파이(`UComboEventAN`)가 GameplayEvent로 알린다. 무기별 차이는 `UWeaponDefinitionDA`의 데이터로 둔다. |
| 피해 | 피해 계산은 실행 계산(`*EC`) 하나로 모은다. 방어막 → 체력 순서로 깎는다. |
| 룬 | `URuneCombatComp`가 `BaseRunes`(영구) + `RunTempRunes`(임시)를 합산해 룬별 중첩 수(1~3)를 관리한다. 4개 최초 발동 훅에서 `URuneDefinitionDA`에 지정된 GE를 중첩 수를 레벨로 적용한다. 룬 효과는 `URuneGE` 계열, 연출은 `*GC`로 만든다. |
| 상태이상 | 화상, 기절, 넉백 등은 GE와 GameplayTag로 표현한다. 후속 처리는 효과 자신의 이벤트로 한다. (AGENTS.md 3장) |
| 수치 | GE 수치는 CurveTable(`CT_`) 또는 DataAsset에서 SetByCaller로 넘긴다. GE 에셋 안에 수치를 직접 적지 않는다. |
| 태그 | GameplayTag는 C++ 네이티브 태그로 한 파일에 모아 정의한다. |

---

## 클래스 구조

### 상속 구조

```
ACharacter
└ ACombatChar (abstract, IAbilitySystemInterface)   Character/CombatChar
  ├ APlayerChar (abstract, 쿼터뷰 카메라)             Player/PlayerChar
  └ AEnemyChar (예정, M2-4)

AGameModeBase
└ ARAGM                                              Framework/RAGM

APlayerController
└ ARAPC (abstract, WASD·회피·공격 입력, 마우스 조준)  Framework/RAPC

UGameplayAbility
├ UComboAttackGA (무기 3연타)                        GAS/Ability/ComboAttackGA
└ UDodgeGA (회피, 무적·쿨다운)                       GAS/Ability/DodgeGA

UGameplayEffectExecutionCalculation
└ UStatDamageEC (공용 피해 계산)                     GAS/Effect/StatDamageEC

UPrimaryDataAsset
└ UWeaponDefinitionDA (무기 정의, 에셋 타입 Weapon)  Data/WeaponDefinitionDA

UAnimNotify
└ UComboEventAN (몽타주 → GameplayEvent)            Animation/ComboEventAN

UAttributeSet
└ UStatAttrSet                                       GAS/StatAttrSet
```

### 블루프린트 연결 현황 (2026-11-24, T002 완료 후 에디터 MCP로 확인)

| 블루프린트 | 부모 클래스 | 설정 |
| :--- | :--- | :--- |
| `/Game/RA/Framework/GM_Default` | `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`. `DefaultEngine.ini`의 `GlobalDefaultGameMode` |
| `/Game/RA/Player/BP_PlayerChar` | `APlayerChar` | 메시 `SKM_Manny_Simple` + `ABP_Unarmed`, `InitStatsTable` = `DT_Player_InitStats`, `StartupAbilities` = `GA_Player_HammerCombo`·`GA_Player_Dodge`, `EquippedWeapon` = `DA_Weapon_Hammer` |
| `/Game/RA/Player/PC_Player` | `ARAPC` | `IMC_Player`, `IA_Move`·`IA_Dodge`·`IA_Attack` |
| `/Game/RA/Player/GAS/GA_Player_HammerCombo` | `UComboAttackGA` | 기본값 |
| `/Game/RA/Player/GAS/GA_Player_Dodge` | `UDodgeGA` | 400 / 0.25초 / 쿨다운 0.8초, 쿨다운 GE `GE_Player_DodgeCooldown`(`Cooldown.Dodge` 부여, 시간은 `SetByCaller.Duration`) |
| `/Game/RA/Combat/GE_Combat_Damage` | `UGameplayEffect` | Instant, Execution `UStatDamageEC` |
| `/Game/RA/Weapon/Hammer/DA_Weapon_Hammer` | `UWeaponDefinitionDA` | 몽타주 `AM_Player_HammerCombo`(임시, 섹션 `Melee01~03`, `UComboEventAN` 노티파이), 피해 GE `GE_Combat_Damage` |
| `/Game/RA/Test/001_PlayerMoveCombo/GM_Test_PlayerMoveCombo` | `ARAGM` | 테스트 레벨 Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/001_PlayerMoveCombo/BP_Test_PlayerMoveCombo_Dummy` | `ACombatChar` | 허수아비. 체력 100, 이동 속도 0 |

- `Content/TopDown/` 블루프린트(`BP_TopDownGameMode`·`BP_TopDownController`·`BP_TopDownCharacter`)는 더 이상 쓰지 않지만 수정하지 않았다. 템플릿 블루프린트는 재부모화하지 않는다.
- `/Game/TopDown/Lvl_TopDown`은 쓰지 않으며 건드리지 않는다(사용자 결정). 자체 GameMode Override(`BP_TopDownGameMode`)가 있어 `GlobalDefaultGameMode`가 적용되지 않는다. 플레이어 전투는 `Lvl_Test_PlayerMoveCombo`에서 확인한다.
- 몽타주 섹션 이름은 `UWeaponDefinitionDA::Steps[].SectionName`과만 맞으면 된다. 섹션 링크가 있어도 `UComboAttackGA`가 다음 입력이 없을 때 `Montage_SetNextSection(현재, None)`으로 끊는다.

### 클래스별 역할

| 클래스 | 위치 | 역할 |
| :--- | :--- | :--- |
| `ACombatChar` | `Public/Character/CombatChar.h` | ASC(`UAbilitySystemComponent`)와 `UStatAttrSet`을 소유한다. `BeginPlay`에서 ASC 초기화 → `InitStatsTable`로 능력치 초기화 → `StartupAbilities` 부여 → `StartupEffects` 적용 순서로 진행한다. 체력이 0이 되면 `State.Dead` 태그를 붙이고 `HandleDeath()`를 한 번 호출한다. `MoveSpeed` 변경은 `MaxWalkSpeed`에 반영한다. |
| `UStatAttrSet` | `Public/GAS/StatAttrSet.h` | `Health`, `MaxHealth`, `Shield`, `AttackPower`, `DamageReduction`, `MoveSpeed`와 메타 속성 `Damage`. `Damage`에 들어온 피해를 방어막 → 체력 순서로 깎는다. 피해량 계산(감소율 적용 등)은 EC에서 하고, 이 클래스는 적용만 한다. |
| `RATags` | `Public/GAS/RAGameplayTags.h` | 네이티브 GameplayTag 모음. 새 태그는 이 파일과 `.cpp`에만 추가한다. |
| `ARAPC` | `Public/Framework/RAPC.h` | WASD 이동(카메라 Yaw 기준), Space 회피(`Ability.Dodge` 활성화), 좌클릭 공격. `PlayerTick`에서 마우스 커서 광선과 폰 높이 수평면의 교점을 향해 폰을 돌린다(`bFaceCursor`, `FaceCursorRotationRate` 0이면 즉시, `FaceCursorBlockedTags` 기본 `State.AimLocked`. 회피 중에도 마우스 쪽을 본다). 공격은 클릭한 순간의 커서 방향으로 나간다: 콤보 시작 시 폰을 그 방향으로 돌린 뒤 활성화하고, 다음 타 예약 시 `Event.Input.Attack`의 `EventMagnitude`에 조준 Yaw를 담는다. `APlayerChar`는 `bOrientRotationToMovement`를 끄고 커서는 보이게 한다. 공격은 소유자에게 `Ability.Combo` 태그가 없으면 콤보를 시작하고, 있으면 `Event.Input.Attack`을 보내 다음 타를 예약한다. 입력 에셋은 블루프린트 기본값에서 지정한다. |
| `UWeaponDefinitionDA` | `Public/Data/WeaponDefinitionDA.h` | 무기 하나 = 에셋 하나. 콤보 몽타주, 타별 설정(`FWeaponComboStep`: 섹션 이름, 피해 배율, 판정 오프셋·길이·반지름, 피니시 여부), 피해 GE. `ACombatChar::EquippedWeapon`으로 장착한다. |
| `UComboAttackGA` | `Public/GAS/Ability/ComboAttackGA.h` | 장착 무기의 몽타주를 첫 타부터 재생. `Event.Input.Attack`으로 다음 타 예약, `Event.Combo.Hit` 시점에 구 스윕 판정 → 대상별 피해 GE 적용(`SetByCaller.DamageMultiplier`) → 자신에게 룬 훅(`Event.Rune.BasicHit` 또는 `ComboFinisherHit`) 전송. `Event.Combo.Next` 시점에 예약이 있으면 다음 섹션, 없으면 현재 섹션에서 끝낸다. 진행 중에는 `Ability.Combo` 태그를 가진다. 방향 고정(모든 공격 공통): 활성화 순간 `State.AimLocked`(루스 태그)를 붙여 클릭한 방향으로 고정한다. 다음 타 예약 입력의 `EventMagnitude`(클릭 순간의 조준 Yaw)를 기억했다가 다음 타가 시작될 때 그 방향으로 돌린다. 어빌리티가 끝나면(완료·취소) 뗀다. |
| `UDodgeGA` | `Public/GAS/Ability/DodgeGA.h` | 마지막 입력 방향(없으면 정면)으로 루트 모션 이동. 캐릭터 방향은 바꾸지 않는다. 이동 중 `State.Dodging`, 진행 중인 콤보 취소. 쿨다운 GE에 `SetByCaller.Duration`으로 시간을 넘긴다. 거리·시간·쿨다운은 블루프린트 기본값. |
| `UStatDamageEC` | `Public/GAS/Effect/StatDamageEC.h` | 최종 피해 = 공격자 `AttackPower` × `SetByCaller.DamageMultiplier` × (1 − 대상 `DamageReduction`). 대상이 `State.Dodging`이면 0. 결과를 대상의 `Damage` 메타 속성에 더한다. |
| `UComboEventAN` | `Public/Animation/ComboEventAN.h` | 몽타주의 지정 시점에 소유자에게 `EventTag`(Event.Combo.Hit / Event.Combo.Next) GameplayEvent를 보낸다. |

### GameplayTag

| 분류 | 태그 |
| :--- | :--- |
| 상태 | `State.Dead`, `State.Dodging`, `State.AimLocked` |
| 상태이상 | `Status.Burn`, `Status.Stun`, `Status.Slow` |
| 어빌리티 | `Ability.Combo`, `Ability.Dodge` |
| 쿨다운 | `Cooldown.Dodge` |
| 입력·콤보 이벤트 | `Event.Input.Attack`, `Event.Combo.Hit`, `Event.Combo.Next` |
| 룬 최초 발동 훅 | `Event.Rune.BasicHit`, `Event.Rune.ComboFinisherHit`, `Event.Rune.RoomEnter`, `Event.Rune.EnemyKill` |
| SetByCaller | `SetByCaller.Damage`, `SetByCaller.Magnitude`, `SetByCaller.DamageMultiplier`, `SetByCaller.Duration` |

### 능력치 초기화 테이블

`ACombatChar::InitStatsTable`에는 행 구조가 `AttributeMetaData`인 DataTable을 넣는다. 행 이름은 `StatAttrSet.<속성 이름>`이고, `BaseValue` 열에 초깃값을 적는다. (예: `StatAttrSet.MaxHealth`, `StatAttrSet.Health`) 테이블이 없거나 `MoveSpeed` 행이 없으면 이동 속도는 이동 컴포넌트 기본값을 쓴다.

### 알려진 제한

- 콤보 판정은 자기 자신만 제외한다. 팀 구분이 없어서 적끼리도 맞을 수 있다. 적을 만드는 M2-4에서 팀 필터를 추가한다.
- 무기 메시 부착(`UWeaponDefinitionDA::Mesh`, `AttachSocketName`)은 데이터만 있고 부착 코드는 아직 없다. 망치 메시가 생기면 추가한다.
