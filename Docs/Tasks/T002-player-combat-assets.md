# T002 플레이어 이동·회피·망치 콤보 에디터 구성
- 마일스톤: M1-1 (에디터 구성 부분. C++은 Claude가 완료)
- 담당: Claude (에디터 MCP 사용. 2026-11-24 Codex에서 변경)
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
- [x] 프로젝트 파일 재생성과 빌드 성공 (AGENTS.md 6장)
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

### 상태 — 부분 작업, T002 미완료 (2026-11-24)
- 사용자 후속 지시에 따라 추가 에디터 구성을 중단하고 현재 변경분을 검증·커밋·초안 PR로 제출한다.
- main 최신 상태 확인 후 feat-player-combat-assets 브랜치를 생성했다.
- 사용자 지정에 따라 BP_Player 대신 명명 규칙에 맞는 BP_PlayerChar를 생성했다. 남은 연결에도 이 이름을 사용한다.
- C++ 및 DefaultEngine.ini 변경 없음. 기본 플레이 경로는 기존 설정이다.

### 변경한 파일
에셋 15개 모두 UE 5.8.4 에디터 MCP로 생성·저장했다.
- RA/Content/RA/Player/Input/: IA_Move, IA_Dodge, IA_Attack, IMC_Player (4개 .uasset)
- RA/Content/RA/Combat/GE_Combat_Damage.uasset
- RA/Content/RA/Player/GAS/: GE_Player_DodgeCooldown, GA_Player_HammerCombo, GA_Player_Dodge (3개 .uasset)
- RA/Content/RA/Player/Data/DT_Player_InitStats.uasset
- RA/Content/RA/Player/: BP_PlayerChar, PC_Player (2개 .uasset)
- RA/Content/RA/Framework/GM_Default.uasset
- RA/Content/RA/Test/001_PlayerMoveCombo/: GM_Test_PlayerMoveCombo, BP_Test_PlayerMoveCombo_Dummy, DT_Test_PlayerMoveCombo_DummyStats (3개 .uasset)
- 이 요청서: 검증 결과와 미완료 내역.

### 실제로 넣은 수치와 설정
- IA_Move: Axis2D, Cumulative. IA_Dodge/IA_Attack: Boolean.
- IMC_Player: W=Move+YXZ, S=Move+YXZ+Negate, A=Move+Negate, D=Move, SpaceBar=Dodge, LeftMouseButton=Attack. Negate X/Y/Z=true(기본값). 매핑 및 모디파이어 인스턴스 재조회 완료.
- DT_Player_InitStats BaseValue: MaxHealth=100, Health=100, Shield=0, AttackPower=10, DamageReduction=0, MoveSpeed=500.
- DT_Test_PlayerMoveCombo_DummyStats BaseValue: MaxHealth=100, Health=100, Shield/AttackPower/DamageReduction/MoveSpeed=0.
- 두 테이블의 나머지 메타데이터는 기본값(MinValue=0, MaxValue=1, DerivedAttributeInfo 비어 있음, bCanStack=false). 아직 캐릭터에 연결하지 않았다.
- GE_Combat_Damage: Instant, Executions에 StatDamageEC 1개.
- GE_Player_DodgeCooldown: HasDuration, SetByCaller.Duration. TargetTagsGameplayEffectComponent 생성 완료, Cooldown.Dodge 부여 태그는 미설정.
- GA_Player_HammerCombo: 기본값 유지, bDrawDebugHit=false 확인.
- GA_Player_Dodge: 생성만 완료. 실제 기본값 DodgeDistance=0, DodgeDuration=0.1, CooldownDuration=0, CooldownGameplayEffectClass=None. 요청된 400/0.25/0.8은 미설정.
- BP_PlayerChar/PC_Player/GM_Default/테스트 GM/허수아비 BP: 지정된 C++ 부모로 생성만 완료. 메시·능력치·입력·무기·Pawn/PC 참조 연결은 미완료.

### 검증 결과
- 프로젝트 파일 재생성: 성공. 설치 엔진 Build.bat -projectfiles -project=.../RA.uproject -game -rocket, Result: Succeeded.
- 이후 RAEditor / Win64 / Development 빌드: 성공. 첫 검증에서 4개 작업 컴파일·링크 성공. 최종 검증은 Target is up to date 및 Result: Succeeded.
- VS2022의 .NET 10 C# 프로젝트 미지원 안내가 있었으나 생성과 C++ 빌드는 성공했다.
- 블루프린트 9개: MCP compile_blueprint(warnings_as_errors=true) 모두 성공.
- 에셋 15개: MCP save_assets 성공. 입력·테이블 행·회피 기본값·콤보 디버그 플래그 재조회 완료.
- PIE 기능 테스트: 미실시. 테스트 레벨 미생성으로 이동·회피·콤보·피해량 기준은 미완료다.

### 테스트 폴더 및 에디터에서 해야 할 일
- 테스트 폴더: Content/RA/Test/001_PlayerMoveCombo.
- 새 테스트 에셋: GM_Test_PlayerMoveCombo, BP_Test_PlayerMoveCombo_Dummy, DT_Test_PlayerMoveCombo_DummyStats.
- 재사용 예정: 본편 BP_PlayerChar, PC_Player. 아직 연결하지 않았다.
- GE_Player_DodgeCooldown에 Cooldown.Dodge 설정. GA_Player_Dodge에 400/0.25/0.8 및 쿨다운 GE 연결.
- AM_Player_HammerCombo와 DA_Weapon_Hammer 생성·설정. 프로젝트에 MM_Attack_01/02/03이 존재하나 몽타주는 미생성.
- 몽타주 Attack1/2/3 섹션 자동 연결 해제 및 Hit/Next 노티파이 설정. 일반 MCP 프로퍼티 목록에 CompositeSections/Notifies가 없어 전용 도구 지원 여부 추가 확인 필요. 지원 불가로 확정한 것은 아니다.
- BP_PlayerChar의 메시·AnimBP·테이블·StartupAbilities·무기, PC_Player 입력 참조, 두 GM의 Pawn/PC, 허수아비 테이블 연결.
- 템플릿 조회 결과: SKM_Manny_Simple, ABP_Unarmed, 상대 위치 Z=-95, 회전 Yaw=-90, 스케일 1. 슬롯 노드 존재 여부 미확인. 템플릿 수정 없음.
- Lvl_Test_PlayerMoveCombo 생성: 바닥·조명·PlayerStart·허수아비 3개, GameMode Override=GM_Test_PlayerMoveCombo.
- GlobalDefaultGameMode를 GM_Default로 변경하고 Lvl_TopDown 시작 Pawn 및 레벨 GameMode Override 영향 확인.
- 확인 순서: 테스트 레벨 PIE → WASD 화면 기준 이동·방향 → Space 입력 방향 회피 및 0.8초 재사용 제한 → 좌클릭 1/2/3타와 입력 중단 → 허수아비 피해 10/10/16 → 콤보 중 회피 취소.
- 임시로 만든 에셋: 없음. 몽타주도 아직 만들지 않았다.

### 동작 설명 및 Architecture.md 반영 사항
- 시작 조건: 생성한 에셋을 기본 게임에 연결하지 않아 새 플레이 동작이 시작되지 않는다.
- 처리 흐름: (1) IMC_Player에 키→IA 매핑 준비. (2) 두 테이블에 초기 능력치 준비. (3) 피해 GE에 StatDamageEC 실행 설정. 아직 이들을 플레이어·컨트롤러·GameMode 참조로 연결하지 않았다.
- 결과: 콘텐츠 브라우저에 편집 가능한 에셋 15개 추가. 실제 이동·회피·콤보 결과는 미검증.
- 조정 위치: Player/Input의 IA/IMC, Player/Data의 DT_Player_InitStats.BaseValue, Combat/GE_Combat_Damage.Executions, Player/GAS의 GA/GE 기본값, 테스트 데이터 테이블.
- 제한: 남은 연결과 플레이 검증 전까지 T002 완료 또는 게임플레이 사용 가능으로 판단하면 안 된다.
- Architecture.md 반영 제안: C++ 구조 변경 없음. 새 BP_PlayerChar/PC_Player/GM_Default는 생성됐으나 연결·런타임 검증 전으로 구분한다. 기존 컨텍스트의 클릭 이동 설명도 현재 ARAPC의 WASD 구현과 다르므로 후속 정리 필요.
