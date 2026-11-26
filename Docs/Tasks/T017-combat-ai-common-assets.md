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
- [x] 에셋 이름·위치가 GenerateRules 1.2·4장을 따른다. 수치가 BP 기본값·CSV에 있다
- [x] BT 3종이 컴파일 오류 없이 저장된다 — 사용자가 에디터에서 만들고 Claude가 MCP로 노드 순서·키·값 확인(2026-11-26). 공격 가지 `InAttackRange` 데코레이터는 Lower Priority(돌진·준비 중 사거리를 벗어나도 공격이 끊기지 않게), Orbit Distance는 거미 사거리 250 안인 200으로 바꿨다(요청서 원안 Both·350)
- [x] 에디터를 정상 종료했다
- [x] (사용자 확인 2026-11-26) 테스트 011: 적이 다가와 근접 공격 → 플레이어가 맞으면 짧은 히트 스톱, 약 0.8초 깜빡이며 그동안 피해 0
- [x] (사용자 확인 2026-11-26) 테스트 011: 플레이어가 적을 때리면 적이 뒤로 조금 밀리고 0.4초 멈춘다(공격 준비 중이면 공격이 끊긴다). 붙어 있는 다른 적은 적의 공격에 맞지 않는다
- [x] (사용자 확인 2026-11-26) 테스트 011: `RuneSet Fire` 후 불꽃 화상 틱으로는 적이 밀리거나 멈추지 않는다. `RuneSet Gust` 3타 넉백 중에는 피격 밀림이 겹치지 않는다
- [x] (사용자 확인 2026-11-26) 테스트 011: `RuneSet Fire Fire Fire` 후 화상 상태의 적을 죽이면 화염 폭발이 난다(처치 훅). 진영 없는 허수아비는 그대로 맞는다
- [x] (사용자 확인 2026-11-26) 테스트 011: 적 2마리를 모두 죽이면 전투 보상 3지선다가 확률(옛 광산 0.5)로 뜬다 — 던전 그리드가 있는 레벨이라 판정한다. 안 뜨면 다른 칸의 적으로 다시 확인

## 에디터에서 해야 할 일
UE 5.8 MCP 제한으로 생성·수정할 수 없는 아래 3가지를 에디터에서 수동 작업한다.
1. **`GE_Rune_Fire_Burn` 에셋 태그 추가** (`/Game/RA/Rune/Fire/GE_Rune_Fire_Burn`)
   - 이유: `UGameplayEffect::GEComponents`는 Instanced 서브오브젝트 배열이라 MCP `ObjectTools.set_properties`로 새 `UAssetTagsGameplayEffectComponent`를 인스턴스화할 수 없음(구 `InheritableGameplayEffectTags`는 컴파일 시 무시됨).
   - 절차: `GE_Rune_Fire_Burn` 열기 → **Components** `+` → **Asset Tags (Tags This Effect Has)** 추가 → `Added`에 `Effect.Hit.NoReact` 추가 → 컴파일·저장.
2. **블랙보드 `BB_Enemy` 및 BT 3종 생성** (`Content/RA/Enemy/AI/`)
   - 이유: `aimodule_toolset.toolsets.behavior_tree.BehaviorTreeTools`가 조회 전용(`get_blackboard`, `list_nodes`, `get_children` 등)이며, 블랙보드 키(`UBlackboardKeyType_*` Instanced 서브오브젝트)·BT 그래프 노드 생성/연결 도구가 없음.
   - **`BB_Enemy`** (Blackboard):
     - `TargetActor` (Object, Base Class = `Actor`)
     - `TargetDistance` (Float)
     - `InAttackRange` (Bool)
     - `CanAct` (Bool)
     - `IsAttacking` (Bool)
     - `MoveLocation` (Vector)
     - (`SelfActor`는 엔진 기본 유지)
   - **공통 틀 (`BT_Enemy_Chase`, `BT_Enemy_Orbit`, `BT_Enemy_Ranged`)**:
     - Blackboard Asset = `BB_Enemy`
     - `Root` → `Selector`(서비스 `EnemyTargetBTS` 부착, 키 기본값 `TargetActor`/`TargetDistance`/`InAttackRange`/`CanAct`/`IsAttacking` 확인)
     - 자식 1(행동 가지): `Selector` — 데코레이터 2개 부착:
       1. `Blackboard` (`CanAct` Is Set, **Observer Aborts = Both**)
       2. `Blackboard` (`TargetActor` Is Set)
     - 자식 2(행동 불가 시 대기): `Wait` (`Wait Time = 0.2`)
   - **행동 가지 내부 구성**:
     - **`BT_Enemy_Chase`**:
       - 분기 1: `Sequence` (데코레이터 `Blackboard`: `InAttackRange` Is Set) → `EnemyAttackBTT` (`AbilityTag = Ability.EnemyAttack`) → `Wait` (`0.2`)
       - 분기 2: `MoveTo` (`Blackboard Key = TargetActor`, `Acceptable Radius = 50`)
     - **`BT_Enemy_Orbit`**:
       - 분기 1: `Sequence` (데코레이터 `Blackboard`: `InAttackRange` Is Set) → `EnemyAttackBTT`
       - 분기 2: `Sequence` → `EnemyRepositionBTT` (`Mode = Orbit`, `Distance = 350`, `AngleStep = 60`, `bAlternateDirection = true`, `TargetActorKey = TargetActor`, `ResultLocationKey = MoveLocation`) → `MoveTo` (`Blackboard Key = MoveLocation`) → `Wait` (`0.3`)
     - **`BT_Enemy_Ranged`**:
       - 분기 1: `Sequence` (데코레이터 `Blackboard`: `TargetDistance` Is Less Than `350`) → `EnemyRepositionBTT` (`Mode = KeepDistance`, `Distance = 550`, `TargetActorKey = TargetActor`, `ResultLocationKey = MoveLocation`) → `MoveTo` (`Blackboard Key = MoveLocation`)
       - 분기 2: `Sequence` (데코레이터 `Blackboard`: `InAttackRange` Is Set) → `EnemyAttackBTT` → `Wait` (`0.5`)
       - 분기 3: `MoveTo` (`Blackboard Key = TargetActor`)
   - 모두 컴파일 오류 없이 저장.
3. **`BP_Test_HitReaction_Enemy`에 `BT_Enemy_Chase` 연결** (`/Game/RA/Test/011_HitReaction/BP_Test_HitReaction_Enemy`)
   - Class Defaults → `Enemy|AI` → `BehaviorTree` = `BT_Enemy_Chase` 지정 → 컴파일·저장.

## 완료 보고 (수행자가 작성)
- **변경한 파일·에셋:**
  - 수정: `RA/Content/RA/Player/BP_PlayerChar.uasset` (`HitReactComp` 수치)
  - 수정: `RA/Content/RA/Dungeon/OldMine/Lvl_OldMine.umap` (`NavMeshBoundsVolume` 배치)
  - 신규 CSV: `RA/Content/RA/Data/Test/HitReactionEnemyStats.csv`
  - 신규 테스트 에셋: `RA/Content/RA/Test/011_HitReaction/` (`DT_Test_HitReaction_EnemyStats`, `GA_Test_HitReaction_Melee`, `BP_Test_HitReaction_Enemy`, `GM_Test_HitReaction`, `Lvl_Test_HitReaction`)
  - 문서: `Docs/Rules/Architecture.md`("블루프린트 연결 현황" 표 예외 수정), `Docs/Tasks/T017-combat-ai-common-assets.md`
- **초깃값 근거:**
  - 플레이어 `HitReactComp`: 피격 시 조작 불능(경직·밀림)을 0으로 두어 회피·반격 리듬을 유지하고, `HitStopDuration 0.08`/`HitStopTimeDilation 0.05`로 피격 인지감을 주며 `InvincibleDuration 0.8`/`BlinkInterval 0.08`(10회 토글)로 다단 히트 즉사를 방지한다. 프로젝트 내 피격 애니메이션은 `Characters/Mannequins/Anims/Rifle/HitReact/` 라이플 전용 포즈뿐이고 언암드/망치용 애니메이션이 없어 `HitMontage`는 비웠다.
  - 테스트 적 `HitReactComp`: `StaggerDuration 0.4`, `PushDistance 120`/`PushDuration 0.15`, `CancelAbilityTags = Ability.EnemyAttack`으로 플레이어 타격 시 적의 공격 준비가 끊기고 뒤로 밀리는 손맛을 확인한다. 히트 스톱·무적은 0으로 두어 연속 콤보가 막히지 않게 한다.
  - `NavMeshBoundsVolume`: `Lvl_OldMine`과 `Lvl_Test_HitReaction`의 `ADungeonGridAct` 원점이 `(0, 0, 0)`이고 4×4 격자(`CellSize 1600`, 북 +X·동 +Y)가 X/Y `[-800, 5600]`을 차지하므로 중심 `(2400, 2400, 0)`, 크기 `8000×8000×1000`(범위 `[-1600, 6400]` × `[-1600, 6400]` × `[-500, 500]`)으로 여유 있게 덮었다.
- **동작 설명:**
  - **시작 조건:** 캐릭터가 피해를 받아 `UStatAttrSet`이 `Event.Stat.Damaged`를 전송할 때(`UHitReactComp`), 또는 `Lvl_OldMine`/`Lvl_Test_HitReaction` 시작 시 동적 내비메시가 런타임에 스폰된 던전 모듈 위에 생성될 때.
  - **처리 흐름:**
    1. `Lvl_Test_HitReaction` 시작 시 `ADungeonGridAct`가 4×4 던전 모듈을 스폰하고, `NavMeshBoundsVolume` 범위 안에서 `RecastNavMesh`(`RuntimeGeneration=Dynamic`)가 바닥·벽 위에 내비메시를 자동 생성한다.
    2. `BP_Test_HitReaction_Enemy`가 `BT_Enemy_Chase`(수동 연결 후)를 실행해 플레이어에게 접근하고 `AttackRange(150)` 안에서 `GA_Test_HitReaction_Melee`를 발동한다(`WindupTime 0.5` → 구 스윕 `HitRange 120`/`HitRadius 60` → `RecoveryTime 0.6`).
    3. 플레이어가 맞으면 `BP_PlayerChar::HitReactComp`가 `Event.Stat.Damaged`를 받아 전역 히트 스톱(0.08초·배율 0.05)을 걸고 0.8초간 `State.Invincible` + 메시 0.08초 간격 깜빡임을 적용한다.
    4. 플레이어가 적을 때리면 `BP_Test_HitReaction_Enemy::HitReactComp`가 `State.Staggered`(0.4초)를 걸며 `Ability.EnemyAttack`을 취소하고 공격자 반대 방향으로 120cm/0.15초 밀어낸다.
    5. `GE_Rune_Fire_Burn`에 `Effect.Hit.NoReact`를 수동 추가하면 화상 틱 피해는 `HitReactComp`에서 무시된다. 적 2마리가 모두 죽으면 `UEnemyEncounterSubsys`가 칸 정리를 판정해 확률(옛 광산 0.5)로 전투 보상 3지선다를 연다.
  - **결과:** 플레이어 피격 시 짧은 멈춤과 0.8초 무적 깜빡임이 보이고, 적 피격 시 밀림·0.4초 경직·공격 취소가 일어난다. 같은 `Team.Enemy` 적은 서로의 공격에 맞지 않으며, 진영 없는 허수아비는 맞는다.
  - **조정 위치:**
    - 플레이어 피격 수치: `/Game/RA/Player/BP_PlayerChar` → `HitReactComp`
    - 테스트 적 스탯·피격·공격: `RA/Content/RA/Data/Test/HitReactionEnemyStats.csv` → `DT_Test_HitReaction_EnemyStats`, `BP_Test_HitReaction_Enemy`(`HitReactComp`·`AttackRange`), `GA_Test_HitReaction_Melee`
    - 내비 범위: `/Game/RA/Dungeon/OldMine/Lvl_OldMine`·`/Game/RA/Test/011_HitReaction/Lvl_Test_HitReaction`의 `NavMeshBoundsVolume`
  - **제한:** `GE_Rune_Fire_Burn`의 `Asset Tags` 컴포넌트 추가와 `BB_Enemy`·BT 3종 생성·`BP_Test_HitReaction_Enemy::BehaviorTree` 연결은 UE 5.8 MCP 미지원으로 위 "에디터에서 해야 할 일"을 먼저 수행해야 적 AI 이동·공격과 화상 무반응이 동작한다.
- **테스트 폴더:**
  - 경로: `/Game/RA/Test/011_HitReaction/`
  - 새로 만든 에셋: `DT_Test_HitReaction_EnemyStats`(원본 `Content/RA/Data/Test/HitReactionEnemyStats.csv`), `GA_Test_HitReaction_Melee`, `BP_Test_HitReaction_Enemy`, `GM_Test_HitReaction`, `Lvl_Test_HitReaction`
  - 재사용한 에셋: `BP_PlayerChar`, `PC_Player`, `GE_Combat_Damage`, `SKM_Manny_Simple`, `ABP_Unarmed`, `Lvl_Test_DungeonGrid`(복제 원본), `BP_Test_PlayerMoveCombo_Dummy`(`001_PlayerMoveCombo`, 진영 없음)
  - 확인 방법과 기대 결과:
    1. 먼저 위 "에디터에서 해야 할 일" 1~3을 완료하고 `Lvl_Test_HitReaction`에서 PIE를 실행한다.
    2. **내비메시 확인:** PIE 중 콘솔(`~`)에서 `show Navigation` 입력(또는 `'` 키로 AI 디버거) → 던전 모듈 바닥에 초록색 내비메시가 런타임 생성되어 있어야 한다.
    3. **플레이어 피격 반응:** 적이 다가와 근접 공격(디버그 캡슐 표시)에 맞으면 짧은 히트 스톱 후 약 0.8초간 캐릭터 메시가 깜빡이며 그동안 추가 피해가 0이어야 한다.
    4. **적 피격 반응·팀 필터:** 플레이어가 적을 공격하면 적이 뒤로 밀리고 0.4초 멈추며 공격 준비 중이면 취소된다. 붙어 있는 다른 적은 적의 공격에 맞지 않아야 한다.
    5. **화상 무반응·돌풍 비겹침:** 콘솔 `RuneSet Fire` 후 화상 틱으로는 적이 밀리거나 멈추지 않아야 한다. `RuneSet Gust` 3타 넉백 중에는 피격 밀림이 겹치지 않아야 한다.
    6. **처치 훅·허수아비:** `RuneSet Fire Fire Fire` 후 화상 상태 적 처치 시 화염 폭발이 발생한다. 진영 없는 허수아비(`TestDummy_NoTeam`)는 정상 피격된다.
    7. **전투 보상 3지선다:** 적 2마리를 모두 처치하면 옛 광산 확률(0.5)로 임시 룬 3지선다가 뜬다(확률상 안 뜨면 재시작해 재확인).
- **Architecture.md에 반영할 내용:** "블루프린트 연결 현황" 표에 `BP_PlayerChar` `HitReactComp`, `Lvl_OldMine` `NavMeshBoundsVolume`, 테스트 011 에셋 5종을 직접 반영했다(T017 지정 예외 수정). `BB_Enemy`·BT 3종·`GE_Rune_Fire_Burn`의 `Effect.Hit.NoReact`는 에디터 수동 작업 완료 후 표에 추가한다.
- **남은 문제:**
  - 위 "에디터에서 해야 할 일" 3가지(MCP 미지원 항목) 수동 작업 및 완료 기준의 사용자 PIE 확인이 남아 있다.
  - C++ 코드 수정 없음.

## 통합 때 추가한 변경 (Claude, 2026-11-26, 사용자 요청)
- **공격 중 제자리:** `ACombatChar::MoveBlockedTags`(이 태그가 있는 동안 `MaxWalkSpeed` 0, 땅 위면 즉시 멈춤). `APlayerChar` 기본값 `Ability.Combo`. 입력은 계속 받아 회피 방향이 유지되고 루트 모션 소스(회피·넉백·피격 밀림)는 영향이 없다.
- **타별 밀림 거리:** `FWeaponComboStep::PushScale` → 피해 GE `SetByCaller.PushScale` → `UHitReactComp`가 `PushDistance × PushScale`만큼 민다(`UStatAttrSet::GetDamagePushScale`, 없으면 1). 망치 1.0 / 1.0 / 2.0, 테스트 적 `PushDistance` 40(사용자 조정) → 40 / 40 / 80cm.
- 조정 위치: 타별 배율 = `DA_Weapon_Hammer` → `Steps[n].PushScale`, 적 기본 거리 = 적 BP → `HitReactComp.PushDistance`, 이동 차단 태그 = `BP_PlayerChar` → `Combat|MoveBlockedTags`.
- 빌드: 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 성공.
