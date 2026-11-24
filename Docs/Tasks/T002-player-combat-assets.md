# T002 플레이어 이동·회피·망치 콤보 에디터 구성
- 마일스톤: M1-1 (에디터 구성 부분. C++은 Claude가 완료)
- 담당: Codex (에디터 MCP 사용)
- 브랜치: feat-player-combat-assets
- 먼저 읽을 것: Docs/Rules/Architecture.md "클래스 구조"·"블루프린트 연결 현황", Docs/Rules/GenerateRules.md 1.2·4장, AGENTS.md 7장

## 할 일
C++로 만든 플레이어 전투 클래스를 실제로 쓰는 에셋을 만들고, 기본 GameMode를 새 블루프린트로 바꾼다. 모든 에셋은 에디터 MCP로 만든다. 수치는 아래 **초깃값**을 넣고 완료 보고에 적는다(README에 정해진 수치가 없어서 플레이테스트로 조정할 값이다).

### 1. 입력 — `Content/RA/Player/Input/`
| 에셋 | 내용 |
| :--- | :--- |
| `IA_Move` | Value Type = Axis2D |
| `IA_Dodge` | Value Type = Digital(bool) |
| `IA_Attack` | Value Type = Digital(bool) |
| `IMC_Player` | W → IA_Move (Swizzle YXZ) / S → IA_Move (Swizzle YXZ + Negate) / A → IA_Move (Negate) / D → IA_Move / Space Bar → IA_Dodge / Left Mouse Button → IA_Attack |

### 2. GAS — `Content/RA/Combat/`, `Content/RA/Player/GAS/`
| 에셋 | 부모·종류 | 설정 |
| :--- | :--- | :--- |
| `Combat/GE_Combat_Damage` | GameplayEffect, Instant | Executions에 `UStatDamageEC` 하나. 수치 직접 입력 없음 |
| `Player/GAS/GE_Player_DodgeCooldown` | GameplayEffect, Has Duration | Duration = SetByCaller `SetByCaller.Duration`, Granted Tags = `Cooldown.Dodge` |
| `Player/GAS/GA_Player_HammerCombo` | `UComboAttackGA` | 기본값 그대로 (테스트 중에는 `bDrawDebugHit` = true 가능, 커밋 전 false) |
| `Player/GAS/GA_Player_Dodge` | `UDodgeGA` | DodgeDistance 400, DodgeDuration 0.25, CooldownDuration 0.8, Cooldown Gameplay Effect Class = `GE_Player_DodgeCooldown` |

### 3. 능력치 — `Content/RA/Player/Data/DT_Player_InitStats`
행 구조 `AttributeMetaData`. 행 이름과 BaseValue: `StatAttrSet.MaxHealth` 100, `StatAttrSet.Health` 100, `StatAttrSet.Shield` 0, `StatAttrSet.AttackPower` 10, `StatAttrSet.DamageReduction` 0, `StatAttrSet.MoveSpeed` 500

### 4. 망치 — `Content/RA/Weapon/Hammer/`
- `AM_Player_HammerCombo`: 섹션 `Attack1`, `Attack2`, `Attack3`. **섹션끼리 자동으로 이어지지 않게 링크를 끊는다.** 각 섹션에 `Combo Event` 노티파이(`UComboEventAN`) 두 개를 둔다.
    - 휘두르는 순간: EventTag = `Event.Combo.Hit`
    - 섹션 끝 직전(다음 입력을 받을 수 있는 마지막 시점): EventTag = `Event.Combo.Next`
    - 망치 애니메이션은 아직 없다. 프로젝트 안의 공격 애니메이션을 찾아 쓰고, 없으면 마네킹 애니메이션 하나를 세 구간으로 나눈 **임시 몽타주**로 만든 뒤 보고한다. 몽타주 슬롯은 플레이어 AnimBP에 있는 슬롯을 쓴다(보통 `DefaultSlot`). AnimBP에 슬롯 노드가 없으면 보고한다.
- `DA_Weapon_Hammer` (`UWeaponDefinitionDA`)
    - ComboMontage = `AM_Player_HammerCombo`, DamageEffect = `GE_Combat_Damage`
    - Steps (SectionName / DamageMultiplier / HitForwardOffset / HitRange / HitRadius / bIsFinisher)
        - `Attack1` / 1.0 / 50 / 100 / 90 / false
        - `Attack2` / 1.0 / 50 / 100 / 90 / false
        - `Attack3` / 1.6 / 80 / 80 / 140 / true
    - Mesh는 비워 둔다(망치 메시가 아직 없음)

### 5. 플레이어와 기본 GameMode
| 에셋 | 부모 | 설정 |
| :--- | :--- | :--- |
| `Content/RA/Player/BP_Player` | `APlayerChar` | 메시·AnimBP는 `BP_TopDownCharacter`와 같게. InitStatsTable = `DT_Player_InitStats`, StartupAbilities = [`GA_Player_HammerCombo`, `GA_Player_Dodge`], EquippedWeapon = `DA_Weapon_Hammer` |
| `Content/RA/Player/PC_Player` | `ARAPC` | DefaultMappingContext = `IMC_Player`, MoveAction / DodgeAction / AttackAction = 위 IA 3개 |
| `Content/RA/Framework/GM_Default` | `ARAGM` | DefaultPawnClass = `BP_Player`, PlayerControllerClass = `PC_Player` |

그다음 `RA/Config/DefaultEngine.ini`의 `GlobalDefaultGameMode`를 `GM_Default`로 바꾼다. `Content/TopDown/`의 블루프린트는 수정하지 않는다.

### 6. 테스트 — `Content/RA/Test/001_PlayerMoveCombo/` (AGENTS.md 7장)
| 에셋 | 새로/재사용 | 설정 |
| :--- | :--- | :--- |
| `Lvl_Test_PlayerMoveCombo` | 새로 | 바닥, 조명, PlayerStart, 허수아비 3개. GameMode Override = 아래 GM |
| `GM_Test_PlayerMoveCombo` | 새로 | 부모 `ARAGM`, Pawn = `BP_Player`(재사용), PC = `PC_Player`(재사용) |
| `BP_Test_PlayerMoveCombo_Dummy` | 새로 | 부모 `ACombatChar`. 움직이지 않는 허수아비. InitStatsTable = `DT_Test_PlayerMoveCombo_DummyStats` |
| `DT_Test_PlayerMoveCombo_DummyStats` | 새로 | MaxHealth 100, Health 100, 나머지 0 |

## 수정 가능한 파일
- `RA/Content/RA/` 아래 새 에셋 (위 목록)
- `RA/Config/DefaultEngine.ini` (`GlobalDefaultGameMode` 한 줄만)
- 이 요청서의 완료 보고
- C++ 수정이 필요해 보이면 고치지 말고 보고한다

## 데이터
- 위 표의 초깃값. 완료 보고에 실제로 넣은 값을 적는다.

## 완료 기준
- [ ] 프로젝트 파일 재생성과 빌드 성공 (AGENTS.md 6장)
- [ ] 수치가 하드코딩되지 않고 에디터에서 수정 가능
- [ ] 테스트 폴더 `Content/RA/Test/001_PlayerMoveCombo`에서 동작 확인
    - [ ] WASD로 화면 기준 방향 이동, 캐릭터가 이동 방향을 바라봄
    - [ ] Space로 입력 방향 회피, 0.8초 안에는 다시 회피되지 않음 (`Cooldown.Dodge`)
    - [ ] 좌클릭 1·2·3회로 3연타가 이어지고, 입력을 멈추면 그 타에서 끝남
    - [ ] 허수아비 체력이 10 → 10 → 16씩 줄어듦 (AbilitySystemInspector 또는 `showdebug abilitysystem`)
    - [ ] 콤보 중 회피하면 콤보가 끊기고 회피가 나감
- [ ] 기본 GameMode가 `GM_Default`이고 `Lvl_TopDown`에서도 `BP_Player`로 시작함

## 에디터에서 해야 할 일
- 위 전부 (에디터 MCP로 수행). MCP로 할 수 없는 항목이 있으면 사람에게 넘길 목록으로 보고한다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 테스트 폴더:
- 실제로 넣은 수치:
- 임시로 만든 에셋 (예: 임시 몽타주):
- Architecture.md에 반영할 내용:
- 남은 문제:
