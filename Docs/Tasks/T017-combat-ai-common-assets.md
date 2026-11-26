# T017 공용 전투·AI 에셋: 피격 반응 설정·블랙보드·BT 3종·내비·테스트 011
- 마일스톤: M2-4
- 담당: Gemini (Neon 모델)
- 브랜치: `feat-combat-common-assets` (**T014·T015·T016이 모두 `main`에 머지된 뒤** `main`에서 만든다)
- 먼저 읽을 것: README.md 3장·7.1.1, `AGENTS.md` 3장(에디터 MCP)·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·1.3·4장, `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정(블랙보드 키·내비 항목), T014~T016 완료 보고, 헤더 `HitReactComp.h`·`EnemyChar.h`·`EnemyTargetBTS.h`·`EnemyAttackBTT.h`·`EnemyRepositionBTT.h`·`EnemyMeleeGA.h`·`EnemyAttackGA.h`
- 다음 작업: T018(적 5종)이 이 작업의 블랙보드·BT를 쓴다. T018은 이 작업이 머지된 뒤 시작한다.

> **역할 (시범 분담):** Gemini는 에디터 MCP 에셋·CSV·테스트 폴더·문서를 맡는다. **C++ 코드는 고치지 않는다.** 코드 문제는 완료 보고에 적는다. `Architecture.md`의 "블루프린트 연결 현황" 표는 이 작업 범위로 Gemini가 고친다(커밋 본문에 `예외 수정:`과 사유).

## 구조 (T014~T016까지 올라온 C++)
- `UHitReactComp`(모든 `ACombatChar`에 `HitReactComp`로 붙어 있음, 기본값 0 = 반응 없음), `UHitStopSubsys`
- `AEnemyChar`(BT·AI 수치·드롭), `AEnemyAIC`, BT 노드 `UEnemyTargetBTS`·`UEnemyAttackBTT`·`UEnemyRepositionBTT`
- 적 공격 GA `UEnemyMeleeGA`·`UEnemyChargeGA`·`UEnemyProjectileGA`, `UEnemyReactGA`
- 태그 `State.Staggered`·`State.Invincible`·`Ability.EnemyAttack`·`Effect.Hit.NoReact`·`Event.Hit.Finisher`

## 에디터 MCP (먼저 확인)
- 에디터를 열어야 MCP(`http://127.0.0.1:8000/mcp`)가 뜬다. 다 끝나면 에디터를 정상 종료한다(AGENTS.md 3장).
- **BehaviorTree 도구로 블랙보드·BT(컴포지트·서비스·데코레이터·태스크 노드와 노드 프로퍼티)를 만들 수 있는지 먼저 BT 하나로 확인한다.** 안 되는 부분은 만들지 말고 사용자가 에디터에서 손으로 할 단계 목록으로 완료 보고에 적는다.
- `.uasset`을 파일로 직접 편집하지 않는다. **PIE는 실행하지 않는다.** 커밋하지 않은 사용자 파일(`RA/.mcp.json`, `RA/.cursor/`, `RA/.claude/`, `RA/.narshamcp/`)은 건드리지도 커밋하지도 않는다.

## 할 일

### 1. 피격 반응 설정 (BP 기본값의 `HitReactComp`)
| 대상 | 설정 (초깃값, 근거를 완료 보고에) |
| :--- | :--- |
| `/Game/RA/Player/BP_PlayerChar` | `HitMontage` = 쓸 만한 피격 애니메이션이 프로젝트에 있으면 몽타주(`AM_Player_HitReact`, `Content/RA/Player/Animation/`)로 만들어 넣고 없으면 비움, `StaggerDuration` 0, `PushDistance` 0, `CancelAbilityTags` 비움, `HitStopDuration` 0.08, `HitStopTimeDilation` 0.05, `InvincibleDuration` 0.8, `BlinkInterval` 0.08 |
| 적 공용 기준값 (T018에서 종마다 넣는다. 여기서는 테스트 적에만) | `StaggerDuration` 0.4, `PushDistance` 120, `PushDuration` 0.15, `CancelAbilityTags` = `Ability.EnemyAttack`, 히트 스톱·무적 0 |

### 2. 지속 피해는 반응 없음
- `/Game/RA/Rune/Fire/GE_Rune_Fire_Burn`의 에셋 태그(Asset Tags 컴포넌트)에 `Effect.Hit.NoReact`를 더한다.

### 3. 블랙보드·BT (`Content/RA/Enemy/AI/`)
- `BB_Enemy`: `TargetActor`(Object, 기본 클래스 Actor), `TargetDistance`(Float), `InAttackRange`(Bool), `CanAct`(Bool), `IsAttacking`(Bool), `MoveLocation`(Vector), `SelfActor`(Object, 엔진 기본).
- BT 3종. 모두 루트 아래 Selector에 서비스 `UEnemyTargetBTS`를 붙이고, 행동 가지는 블랙보드 데코레이터 `CanAct` Is Set(**Observer Aborts Both**) + `TargetActor` Is Set으로 감싼다. 행동할 수 없으면 `Wait 0.2`.

| BT | 행동 가지 (Sequence/Selector) | 쓰는 적 (T018) |
| :--- | :--- | :--- |
| `BT_Enemy_Chase` | `InAttackRange` Is Set → `UEnemyAttackBTT` → `Wait 0.2` / 아니면 `MoveTo TargetActor`(AcceptableRadius 50) | 벌레·딱정벌레·박쥐 |
| `BT_Enemy_Orbit` | `InAttackRange` Is Set → `UEnemyAttackBTT` / 아니면 `UEnemyRepositionBTT`(Orbit, Distance 350, AngleStep 60, bAlternateDirection) → `MoveTo MoveLocation` → `Wait 0.3` | 거미 |
| `BT_Enemy_Ranged` | `TargetDistance` < 350(블랙보드 Float 비교) → `UEnemyRepositionBTT`(KeepDistance, Distance 550) → `MoveTo MoveLocation` / `InAttackRange` Is Set → `UEnemyAttackBTT` → `Wait 0.5` / 아니면 `MoveTo TargetActor` | 거미줄 거미 |

### 4. 내비게이션
- `DefaultEngine.ini`에 `RuntimeGeneration=Dynamic`은 이미 있다(바꾸지 않는다).
- `/Game/RA/Dungeon/OldMine/Lvl_OldMine`에 `NavMeshBoundsVolume` 하나: 그리드 원점 기준 4×4 격자(칸 1600) 전체를 덮고 여유를 둔다(예: 중심 (2400, 2400, 0), 크기 8000×8000×1000. 실제 격자 방향은 레벨에서 확인). 보스층 2×1도 같은 원점이라 함께 덮인다.
- 내비가 런타임에 생성되는지 확인할 방법(PIE 중 콘솔 `show Navigation` 또는 `'` 키)을 사용자 확인 절차에 적는다.

### 5. 테스트 011 `Content/RA/Test/011_HitReaction/`
- `Lvl_Test_HitReaction`: `Lvl_Test_DungeonGrid` 복제(던전 그리드 있음), GameMode Override = `GM_Test_HitReaction`. `NavMeshBoundsVolume`(4번과 같은 크기). 입구 칸에 아래 액터를 배치한다.
- `GM_Test_HitReaction`: Pawn `BP_PlayerChar`, PC `PC_Player`(재사용).
- `BP_Test_HitReaction_Enemy`(부모 `AEnemyChar`): 엔진 마네킹 메시(`SKM_Manny_Simple` + `ABP_Unarmed` 재사용), `InitStatsTable` = 새 `DT_Test_HitReaction_EnemyStats`(`AttributeMetaData`, 원본 `Content/RA/Data/Test/HitReactionEnemyStats.csv`: MaxHealth·Health 300, AttackPower 10, MoveSpeed 250), `DefaultOwnedTags` = `Team.Enemy`, `StartupAbilities` = `GA_Test_HitReaction_Melee`, `BehaviorTree` = `BT_Enemy_Chase`, `AttackRange` 150, 1번 적 기준값.
- `GA_Test_HitReaction_Melee`(부모 `UEnemyMeleeGA`): `DamageEffect` = `GE_Combat_Damage`, `DamageMultiplier` 1, `WindupTime` 0.5, `RecoveryTime` 0.6, `Cooldown` 1.0, `HitRange` 120, `HitRadius` 60, `bDrawDebugHit` true.
- 배치: 적 2마리(서로 붙여서, 팀 필터 확인용) + 진영 없는 허수아비 `BP_Test_PlayerMoveCombo_Dummy` 1개 재사용(`BP_Test_RuneEffects_Dummy`는 `Team.Enemy`라 이 확인에 맞지 않는다).

## 수정 가능한 파일·에셋
- `Content/RA/Player/BP_PlayerChar`(HitReactComp만), `Content/RA/Player/Animation/`(피격 몽타주를 만들 때만)
- `Content/RA/Rune/Fire/GE_Rune_Fire_Burn`(에셋 태그만)
- `Content/RA/Enemy/AI/` 새 에셋
- `Content/RA/Dungeon/OldMine/Lvl_OldMine`(NavMeshBoundsVolume만)
- `Content/RA/Data/Test/HitReactionEnemyStats.csv`, `Content/RA/Test/011_HitReaction/`
- `Docs/Rules/Architecture.md`("블루프린트 연결 현황" 표만), 이 요청서의 완료 기준·완료 보고

## 완료 기준
- [ ] 에셋 이름·위치가 GenerateRules 1.2·4장을 따른다. 수치가 BP 기본값·CSV에 있다
- [ ] BT 3종이 컴파일 오류 없이 저장된다(MCP 조회로 노드 구성 확인)
- [ ] 에디터를 정상 종료했다
- [ ] (사용자 확인 필요) 테스트 011: 적이 다가와 근접 공격 → 플레이어가 맞으면 짧은 히트 스톱, 약 0.8초 깜빡이며 그동안 피해 0
- [ ] (사용자 확인 필요) 테스트 011: 플레이어가 적을 때리면 적이 뒤로 조금 밀리고 0.4초 멈춘다(공격 준비 중이면 공격이 끊긴다). 붙어 있는 다른 적은 적의 공격에 맞지 않는다
- [ ] (사용자 확인 필요) 테스트 011: `RuneSet Fire` 후 불꽃 화상 틱으로는 적이 밀리거나 멈추지 않는다. `RuneSet Gust` 3타 넉백 중에는 피격 밀림이 겹치지 않는다
- [ ] (사용자 확인 필요) 테스트 011: `RuneSet Fire Fire Fire` 후 화상 상태의 적을 죽이면 화염 폭발이 난다(처치 훅). 진영 없는 허수아비는 그대로 맞는다
- [ ] (사용자 확인 필요) 테스트 011: 적 2마리를 모두 죽이면 전투 보상 3지선다가 확률(옛 광산 0.5)로 뜬다 — 던전 그리드가 있는 레벨이라 판정한다. 안 뜨면 다른 칸의 적으로 다시 확인

## 에디터에서 해야 할 일
- 위 "할 일" 전부(에디터 MCP). MCP로 안 되는 단계는 완료 보고에 손 작업 목록으로.

## 완료 보고 (수행자가 작성)
- 변경한 파일·에셋:
- 동작 설명: (AGENTS.md 6장 "동작 설명")
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과)
- Architecture.md에 반영할 내용:
- 남은 문제:
