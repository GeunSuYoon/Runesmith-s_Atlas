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
| 공격 | 무기 3연타는 GA로 만든다. 히트 판정은 애님 노티파이 스테이트(`*ANS`)가 연다. 무기별 차이는 `UWeaponDefinitionDA`의 데이터로 둔다. |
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
└ ARAPC (abstract, 템플릿 클릭 이동)                 Framework/RAPC   ※ M1-1에서 WASD 입력으로 교체

UAttributeSet
└ UStatAttrSet                                       GAS/StatAttrSet
```

### 블루프린트 연결 현황 (2026-11-24, 에디터 MCP로 확인)

| 블루프린트 | 부모 클래스 | 상태 |
| :--- | :--- | :--- |
| `/Game/TopDown/Blueprints/BP_TopDownGameMode` | `ARAGM` | 연결됨. `DefaultPawnClass` = `BP_TopDownCharacter`, `PlayerControllerClass` = `BP_TopDownController` |
| `/Game/TopDown/Blueprints/BP_TopDownController` | 엔진 `APlayerController` | **`ARAPC`와 연결 안 됨.** 템플릿 블루프린트가 자체 입력 로직을 가진다 |
| `/Game/TopDown/Blueprints/BP_TopDownCharacter` | 엔진 `ACharacter` | **`APlayerChar`와 연결 안 됨.** 따라서 지금 PIE의 플레이어에는 ASC·`UStatAttrSet`이 없다 |

`APlayerChar`와 `ARAPC`를 상속한 블루프린트는 아직 없다. 템플릿 블루프린트는 재부모화하지 않는다(입력·카메라 로직이 C++와 중복된다). M1-1에서 `Content/RA/Player/` 아래에 `APlayerChar`·`ARAPC`·`ARAGM`을 부모로 하는 블루프린트를 새로 만들고, 프로젝트 기본 GameMode를 그쪽으로 바꾼다. 이후 `Content/TopDown/` 블루프린트는 쓰지 않는다.

### 클래스별 역할

| 클래스 | 위치 | 역할 |
| :--- | :--- | :--- |
| `ACombatChar` | `Public/Character/CombatChar.h` | ASC(`UAbilitySystemComponent`)와 `UStatAttrSet`을 소유한다. `BeginPlay`에서 ASC 초기화 → `InitStatsTable`로 능력치 초기화 → `StartupAbilities` 부여 → `StartupEffects` 적용 순서로 진행한다. 체력이 0이 되면 `State.Dead` 태그를 붙이고 `HandleDeath()`를 한 번 호출한다. `MoveSpeed` 변경은 `MaxWalkSpeed`에 반영한다. |
| `UStatAttrSet` | `Public/GAS/StatAttrSet.h` | `Health`, `MaxHealth`, `Shield`, `AttackPower`, `DamageReduction`, `MoveSpeed`와 메타 속성 `Damage`. `Damage`에 들어온 피해를 방어막 → 체력 순서로 깎는다. 피해량 계산(감소율 적용 등)은 EC에서 하고, 이 클래스는 적용만 한다. |
| `RATags` | `Public/GAS/RAGameplayTags.h` | 네이티브 GameplayTag 모음. 새 태그는 이 파일과 `.cpp`에만 추가한다. |

### GameplayTag

| 분류 | 태그 |
| :--- | :--- |
| 상태 | `State.Dead`, `State.Dodging` |
| 상태이상 | `Status.Burn`, `Status.Stun`, `Status.Slow` |
| 어빌리티 | `Ability.Combo`, `Ability.Dodge` |
| 룬 최초 발동 훅 | `Event.Rune.BasicHit`, `Event.Rune.ComboFinisherHit`, `Event.Rune.RoomEnter`, `Event.Rune.EnemyKill` |
| SetByCaller | `SetByCaller.Damage`, `SetByCaller.Magnitude` |

### 능력치 초기화 테이블

`ACombatChar::InitStatsTable`에는 행 구조가 `AttributeMetaData`인 DataTable을 넣는다. 행 이름은 `StatAttrSet.<속성 이름>`이고, `BaseValue` 열에 초깃값을 적는다. (예: `StatAttrSet.MaxHealth`, `StatAttrSet.Health`) 테이블이 없거나 `MoveSpeed` 행이 없으면 이동 속도는 이동 컴포넌트 기본값을 쓴다.
