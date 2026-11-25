# T012 룬 6종 에셋: DA·GE·효과 액터 BP·후속 GA·중첩 수치 CT·테스트 009
- 마일스톤: M2-1 (M2-G 수치 초안 포함)
- 담당: Gemini (Neon 모델)
- 브랜치: `feat-rune-six-assets` (**T009·T010이 `main`에 머지된 뒤** `main`에서 만든다)
- 먼저 읽을 것: README.md 5장(룬 표)·8.1, `AGENTS.md` 3장(에디터 MCP)·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·1.3·4장, `Docs/Rules/Architecture.md`의 "룬 후속 효과" 결정과 **6종 매핑 표**, "DataTable 원본은 CSV" 결정, T009·T010 완료 보고, 헤더 `RuneDefinitionDA.h`·`RuneEffectAct.h`·`RuneBurstAct.h`·`RuneFieldAct.h`·`RuneKnockbackAct.h`·`RuneChainAct.h`·`RuneFollowUpGA.h`

> **역할 (시범 분담):** Gemini는 에디터 MCP 에셋·CSV·테스트 폴더·문서를 맡는다. **C++ 코드는 고치지 않는다.** 코드 문제는 고치지 말고 완료 보고에 적는다. `Architecture.md`의 "블루프린트 연결 현황" 표는 이 작업 범위로 Gemini가 고친다(사용자 요청 시범 분담. 커밋 본문에 `예외 수정:`과 사유를 적는다).

## 구조 (T009·T010까지 올라온 C++)
- `URuneDefinitionDA`(`FRuneHookEffect`: `Effect`·`Target`·`TargetTagRequirements`(훅 대상 조건)·`SourceTagRequirements`(주인 조건)·`SetByCallerValues`·`bScaleByEventMagnitude`·`DynamicAssetTags`·`SpawnEffectActor`·`SpawnAt`, `FRuneStackLevel`: `Description`·`GrantedTags`·`GrantedEffects`·`GrantedAbilities`)
- 효과 액터 `ARuneBurstAct`·`ARuneFieldAct`·`ARuneKnockbackAct`·`ARuneChainAct`, 후속 어빌리티 `URuneFollowUpGA`
- 능력치: `UStatAttrSet::Healing`(회복은 이 메타 속성에), `FinisherAttackSpeed`, `Shield`. 피해 GE는 `/Game/RA/Combat/GE_Combat_Damage`(`UStatDamageEC`, `SetByCaller.DamageMultiplier`·`SetByCaller.Damage`)를 그대로 쓴다.

## 에디터 MCP (먼저 확인)
- 에디터를 열어야 MCP(`http://127.0.0.1:8000/mcp`)가 뜬다. 다 끝나면 에디터를 정상 종료한다(AGENTS.md 3장).
- GE 컴포넌트(UE 5.3+: `TargetTagsGameplayEffectComponent`·`TargetTagRequirementsGameplayEffectComponent`·`RemoveOtherGameplayEffectComponent`)와 `FScalableFloat`의 CurveTable 행 지정을 MCP로 설정할 수 있는지 먼저 한 에셋으로 확인한다. 안 되는 항목은 만들지 말고 사용자가 에디터에서 손으로 할 단계 목록으로 완료 보고에 적는다.
- `.uasset`을 파일로 직접 편집하지 않는다. **PIE는 실행하지 않는다.** 커밋하지 않은 사용자 파일(`RA/.mcp.json`, `RA/.cursor/`, `RA/.claude/` 등)은 건드리지도 커밋하지도 않는다.

## 할 일

### 1. 중첩 수치 CurveTable
- 원본 CSV `Content/RA/Data/Rune/Stack.csv` → `/Game/RA/Rune/CT_Rune_Stack`(CurveTable, 보간 Constant). 열은 `Name,1,2,3`(열 = 중첩). 고칠 때는 CSV → Reimport(Architecture "DataTable 원본은 CSV"와 같은 규칙).
- 행 이름은 `<룬>.<값>`. README 수치가 있는 값은 그대로, 없는 값(★)은 Gemini가 밸런스 초안으로 정하고 완료 보고에 근거를 적는다.

| 행 | 1 | 2 | 3 | 쓰는 곳 |
| :--- | :---: | :---: | :---: | :--- |
| `Break.FinisherDamage` | 0.6 | 0.9 | 0.9 | 3타 추가 피해 배율 |
| `Break.FinisherSpeedBonus` | 0 | 0.25 | 0.25 | `FinisherAttackSpeed` 가산 |
| `Break.ShockwaveDamage` ★ | 0 | 0 | 0.8 | 충격파 피해 배율 |
| `Break.ShockwaveRadius` ★ | 0 | 0 | 450 | 충격파 반경(cm) |
| `Guard.ShieldRatio` | 0.1 | 0.1 | 0.1 | 방어막 = 최대 체력 × 값 |
| `Guard.BurstDamageRatio` | 0 | 1.0 | 1.0 | 파괴 피해 = 방어막 최고치 × 값 |
| `Guard.BurstRadius` ★ | 0 | 350 | 350 | 파괴 피해 반경 |
| `Guard.RegenDelay` | 0 | 0 | 8 | 재생성 대기(초) |
| `Fire.BurnDamage` ★ | 0.1 | 0.1 | 0.1 | 화상 주기당 배율 |
| `Fire.BurnDuration` ★ | 3 | 3 | 3 | 화상 지속(초) |
| `Fire.BurnPeriod` ★ | 0.5 | 0.5 | 0.5 | 화상 주기(초) |
| `Fire.FieldRadius` ★ | 150 | 225 | 225 | 장판 반경(2중첩 +50%) |
| `Fire.FieldDuration` ★ | 2 | 3 | 3 | 장판 지속(2중첩 +50%) |
| `Fire.ExplosionDamage` ★ | 0 | 0 | 1.0 | 화염 폭발 배율 |
| `Fire.ExplosionRadius` ★ | 0 | 0 | 300 | 화염 폭발 반경 |
| `Gust.Distance` ★ | 350 | 350 | 550 | 넉백 거리 |
| `Gust.Duration` ★ | 0.25 | 0.25 | 0.3 | 넉백 시간 |
| `Gust.MaxChainDepth` | 0 | 2 | 2 | 연쇄 깊이(1중첩은 연쇄 없음) |
| `Gust.CollisionDamage` ★ | 0 | 0.3 | 0.3 | 충돌 피해 배율 |
| `Gust.WallMultiplier` | 1 | 1 | 2 | 벽 충돌 피해 배율 |
| `Lightning.StunDuration` | 1.5 | 2.2 | 2.2 | 기절(초) |
| `Lightning.ChainDamage` ★ | 0 | 0 | 0.5 | 연쇄 번개 배율 |
| `Lightning.ChainRadius` ★ | 0 | 0 | 600 | 연쇄 반경 |
| `Lightning.ChainTargets` | 0 | 0 | 2 | 연쇄 대상 수 |
| `Vampire.KillHealRatio` | 0.08 | 0.14 | 0.14 | 처치 회복 = 최대 체력 × 값 |
| `Vampire.HitHealRatio` | 0.02 | 0.04 | 0.04 | 3타 회복 = 최대 체력 × 값 |
| `Vampire.BloodDamage` | 0 | 0 | 0.4 | 혈기 3타 추가 피해 배율 |

### 2. 에셋 (모두 `Content/RA/Rune/<룬>/`, 이름은 GenerateRules 4장)
수치는 모두 `CT_Rune_Stack` 행(ScalableFloat 값 1 × 행)으로 넣는다. GE 안에 숫자를 직접 적지 않는다(지속 시간·주기·계수도 CT 행). 효과 액터·후속 GA의 `TargetTagRequirements`와 공격 대상 훅의 `TargetTagRequirements`는 **Require `Team.Enemy`**(파쇄 벽 파괴 훅만 예외: 조건 없음). `StackLevels`는 3개(1~3중첩)이고 설명은 README 5장 문구를 쓴다. **단계는 누적되지 않으니** 2·3중첩 단계에 앞 단계의 `GrantedEffects`·`GrantedAbilities`도 다시 넣는다.

| 룬 | 만들 에셋 | `DA_Rune_<룬>` 설정 |
| :--- | :--- | :--- |
| **파쇄** `Break` (기존 `DA_Rune_Break` 고침) | `GE_Rune_Break_FinisherSpeed`(Infinite, `FinisherAttackSpeed` Add = `SetByCaller.Magnitude`), `BP_Rune_Break_Shockwave`(부모 `ARuneBurstAct`: Effect `GE_Combat_Damage`, Radius `Break.ShockwaveRadius`, ConeHalfAngle 45, MaxTargets 0) | 훅 ① 기존 FinisherDamage의 `DamageMultiplier`를 `Break.FinisherDamage` 행으로 ② 기존 WallBreak 그대로 ③ ComboFinisherHit, MinStack 3, Effect 없음, SpawnEffectActor `BP_Rune_Break_Shockwave`, SpawnAt Owner, `DamageMultiplier` = `Break.ShockwaveDamage`. 단계 2·3 `GrantedEffects` = `GE_Rune_Break_FinisherSpeed`(`SetByCaller.Magnitude` = `Break.FinisherSpeedBonus`) |
| **수호** `Guard` | `GE_Rune_Guard_Shield`(Instant, `Shield` Override = AttributeBased `MaxHealth`(Target) × `Guard.ShieldRatio`), `BP_Rune_Guard_ShieldBurst`(Burst: `GE_Combat_Damage`, Radius `Guard.BurstRadius`, 원형), `GA_Rune_Guard_ShieldBurst`(부모 `URuneFollowUpGA`: 트리거 GameplayEvent `Event.Stat.ShieldBroken`, SpawnEffectActor `BP_Rune_Guard_ShieldBurst`, `SetByCaller.Damage` = `Guard.BurstDamageRatio`, bScaleByEventMagnitude), `GA_Rune_Guard_ShieldRegen`(트리거 `Event.Stat.ShieldBroken`, Delay `Guard.RegenDelay`, DelayResetEventTags `Event.Stat.Damaged`, MaxActivations 1, ActivationResetEventTags `Event.Rune.RoomEnter`, SelfEffect `GE_Rune_Guard_Shield`), `GE_Rune_Guard_StaggerResist`(Infinite, 진행 중 요건 Require `State.Shielded`, 부여 태그 `State.StaggerResist`) | 훅 RoomEnter, Target Self, `GE_Rune_Guard_Shield`. 단계 2 `GrantedAbilities` = ShieldBurst. 단계 3 = ShieldBurst + ShieldRegen, `GrantedEffects` = StaggerResist |
| **불꽃** `Fire` | `GE_Rune_Fire_Burn`(HasDuration = `SetByCaller.Duration`, Period `Fire.BurnPeriod`, Execution `UStatDamageEC`, 부여 태그 `Status.Burn`, 대상 기준 중첩 1개·재적용 시 시간 갱신), `BP_Rune_Fire_Field`(부모 `ARuneFieldAct`: Effect `GE_Rune_Fire_Burn`, Radius `Fire.FieldRadius`, EffectLifeSpan `Fire.FieldDuration`, PulseInterval 0.5, MaxInstancesPerSource 3), `BP_Rune_Fire_Explosion`(Burst: `GE_Combat_Damage`, Radius `Fire.ExplosionRadius`, 원형) | 훅 BasicHit·ComboFinisherHit 각각: HookTarget, `GE_Rune_Fire_Burn`(`SetByCaller.Duration` = `Fire.BurnDuration`, `DamageMultiplier` = `Fire.BurnDamage`), SpawnEffectActor `BP_Rune_Fire_Field`, SpawnAt HookTarget. 훅 EnemyKill, MinStack 3, 훅 대상 조건 Require `Status.Burn`, Effect 없음, SpawnEffectActor `BP_Rune_Fire_Explosion`, `DamageMultiplier` = `Fire.ExplosionDamage` |
| **돌풍** `Gust` | `BP_Rune_Gust_Knockback`(부모 `ARuneKnockbackAct`: Distance `Gust.Distance`, Duration `Gust.Duration`, MaxChainDepth `Gust.MaxChainDepth`, PawnHitEffect·WallHitEffect `GE_Combat_Damage`, WallHitDamageMultiplier `Gust.WallMultiplier`) | 훅 ComboFinisherHit, HookTarget, Effect 없음, SpawnEffectActor `BP_Rune_Gust_Knockback`, SpawnAt HookTarget, `DamageMultiplier` = `Gust.CollisionDamage` |
| **벼락** `Lightning` | `GE_Rune_Lightning_Stun`(HasDuration = `SetByCaller.Duration`, 부여 태그 `Status.Stun`), `BP_Rune_Lightning_Chain`(부모 `ARuneChainAct`: Effect `GE_Combat_Damage`, Radius `Lightning.ChainRadius`, MaxTargets `Lightning.ChainTargets`) | 훅 ComboFinisherHit, HookTarget, `GE_Rune_Lightning_Stun`(`SetByCaller.Duration` = `Lightning.StunDuration`). 훅 ComboFinisherHit, MinStack 3, Effect 없음, SpawnEffectActor `BP_Rune_Lightning_Chain`, SpawnAt HookTarget, `DamageMultiplier` = `Lightning.ChainDamage` |
| **흡혈** `Vampire` | `GE_Rune_Vampire_KillHeal`·`GE_Rune_Vampire_HitHeal`(Instant, `Healing` Add = AttributeBased `MaxHealth` × `Vampire.KillHealRatio`/`HitHealRatio`), `GE_Rune_Vampire_BloodCharge`(Infinite, 부여 태그 `Status.BloodCharge`, 중첩 1개), `GA_Rune_Vampire_BloodCharge`(트리거 `Event.Stat.Overheal`, SelfEffect `GE_Rune_Vampire_BloodCharge`), `GE_Rune_Vampire_BloodConsume`(Instant, RemoveOtherGameplayEffect: 부여 태그 `Status.BloodCharge`를 가진 GE 제거) | 훅 순서대로 ① EnemyKill, Self, KillHeal ② ComboFinisherHit, MinStack 3, 주인 조건 Require `Status.BloodCharge`, HookTarget, `GE_Combat_Damage`(`DamageMultiplier` = `Vampire.BloodDamage`, bScaleByEventMagnitude) ③ ComboFinisherHit, MinStack 3, 주인 조건 Require `Status.BloodCharge`, Self, BloodConsume ④ ComboFinisherHit, Self, HitHeal. 단계 3 `GrantedAbilities` = BloodCharge GA |

- 모든 `DA_Rune_*`: `DisplayName`(파쇄·수호·불꽃·돌풍·벼락·흡혈), `RuneTag`(`Rune.<룬>`), `MaxStack` 3. `Icon`은 비워 둔다(M2-E).
- 효과 액터 BP는 연출 없이 기본 모습이면 된다. 보이는 확인용으로 `OnRuneEffectStarted`에서 반경만큼 디버그 구(`Draw Debug Sphere`, 1초)를 그리는 정도는 넣어도 된다.
- `BP_PlayerChar`: `DefaultOwnedTags` = `Team.Player`.
- 모든 블루프린트를 컴파일하고 저장한다.

### 3. 테스트 폴더 `Content/RA/Test/009_RuneEffects/`
| 에셋 | 만드는 방법 | 설정 |
| :--- | :--- | :--- |
| `DT_Test_RuneEffects_DummyStats` | `/Game/RA/Test/001_PlayerMoveCombo/DT_Test_PlayerMoveCombo_DummyStats` 복제 | `StatAttrSet.MaxHealth`·`Health` 2000 |
| `BP_Test_RuneEffects_Dummy` | 블루프린트, 부모 `ACombatChar`(001 허수아비와 같은 구성) | `InitStatsTable` = 위 테이블, `DefaultOwnedTags` = `Team.Enemy`, 이동 속도 0 |
| `BP_Test_RuneEffects_Player` | 블루프린트, 부모 `BP_PlayerChar` | `RuneCombatComp.BaseRunes` = `DA_Rune_Break` ×3 (사용자가 Details에서 바꿔 가며 시험한다) |
| `GM_Test_RuneEffects` | 블루프린트, 부모 `ARAGM` | `DefaultPawnClass` = `BP_Test_RuneEffects_Player`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `Lvl_Test_RuneEffects` | `/Game/RA/Test/002_DungeonGrid/Lvl_Test_DungeonGrid` 복제 | GameMode Override = `GM_Test_RuneEffects`. 그리드 액터 `PreviewDungeon`으로 입구 칸을 확인하고 그 칸에 허수아비 5개를 놓는다: 입구 중심에서 정면 300 지점에 3개(서로 150 간격, 연쇄·충격파용), 벽에서 200 떨어진 곳에 1개(벽 충돌용), 따로 1개. 미리보기는 지우고 저장한다 |
- 재사용: `PC_Player`, `BP_PlayerChar`(부모로만), `DA_Dungeon_OldMine`. 재사용 에셋은 고치지 않는다(`BP_PlayerChar`의 `DefaultOwnedTags`만 위 2번 범위로 고친다).

### 4. 문서
- `Docs/Rules/Architecture.md` "블루프린트 연결 현황" 표에 새 에셋(룬 6종 DA·GE·BP·GA, `CT_Rune_Stack`, 테스트 009)을 넣고 `DA_Rune_Break`·`BP_PlayerChar` 행을 고친다. 기술 결정·상속 구조·클래스별 역할은 Claude가 고쳤다. 다르게 보이면 고치지 말고 보고한다.

## 수정 가능한 파일
- `Content/RA/Rune/` 아래 에셋(기존 `DA_Rune_Break` 포함), `Content/RA/Data/Rune/Stack.csv`
- `/Game/RA/Player/BP_PlayerChar`(`DefaultOwnedTags`만)
- `Content/RA/Test/009_RuneEffects/` 아래 새 에셋
- `Docs/Rules/Architecture.md`의 "블루프린트 연결 현황" 표
- 이 요청서의 "완료 보고" 칸

## 데이터
- `CT_Rune_Stack` ← `Content/RA/Data/Rune/Stack.csv` (새로). ★ 행은 Gemini 초안.

## 완료 기준
- [x] 모든 블루프린트·위젯 컴파일 성공, 에디터 로그에 이 에셋들의 경고·오류 없음 (22개 BP `warnings_as_errors=True` 통과)
- [x] GE·BP에 숫자가 직접 들어가지 않고 `CT_Rune_Stack` 행을 가리킨다
- [ ] 아래 사용자 확인 절차 작성. 동작 확인 항목은 "사용자 확인 필요"로 남긴다 (사용자 확인 필요)
- [x] 에디터 정상 종료

### 사용자 확인 절차 (`Lvl_Test_RuneEffects`, PIE는 사용자가 한다)
`BP_Test_RuneEffects_Player`의 `BaseRunes`를 바꿔 가며 한다(같은 룬 1개 = 1중첩, 3개 = 3중첩). 콘솔 `showdebug abilitysystem`으로 허수아비·플레이어의 체력·방어막·태그를 보고, 출력 로그 `LogRune`으로 발동을 본다.
1. 파쇄 ×1 → 3타로 허수아비 피해(추가 피해 0.6), 금 간 벽 파괴(기존). ×2 → 3타 동작이 빨라짐, 배율 0.9. ×3 → 3타마다 전방 부채꼴 충격파로 뒤쪽 허수아비도 피해.
2. 수호 ×1 → 방에 들어가면 방어막(최대 체력 10%). ×2 → 허수아비 없이는 방어막이 깨지지 않으므로 이 항목은 적(M2-4) 이후 확인. ×3 → 동일(M2-4 이후). 방어막이 있는 동안 `State.Shielded`·`State.StaggerResist` 태그 확인.
3. 불꽃 ×1 → 타격 시 허수아비에 `Status.Burn`, 체력이 주기적으로 줄고 발밑 장판(디버그 구). ×2 → 장판이 더 크고 오래 남음. ×3 화염 폭발은 처치 훅(M2-4) 이후 확인.
4. 돌풍 ×1 → 3타 맞은 허수아비가 밀려남. ×2 → 밀린 허수아비가 다른 허수아비에 부딪혀 그것도 밀리고 둘 다 피해. ×3 → 더 멀리 밀리고, 벽에 부딪히면 피해가 2배.
5. 벼락 ×1 → 3타 시 `Status.Stun` 1.5초, ×2 → 2.2초, ×3 → 주변 허수아비 2명에게 연쇄 피해.
6. 흡혈 ×1 → 체력이 깎인 상태에서 3타 적중 시 최대 체력 2% 회복(처치 회복은 M2-4). ×3 → 체력이 가득 찬 상태에서 3타 → `Status.BloodCharge` → 다음 3타 피해 +40% 후 혈기가 사라졌다가 회복으로 다시 쌓임.

## 에디터에서 해야 할 일
- MCP로 설정하지 못한 항목만 단계 목록으로 완료 보고에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 에셋 경로:
  - 데이터·CurveTable: `RA/Content/RA/Data/Rune/Stack.csv`, `/Game/RA/Rune/CT_Rune_Stack`
  - 파쇄(`Break`): `/Game/RA/Rune/Break/DA_Rune_Break`(수정), `GE_Rune_Break_FinisherSpeed`, `BP_Rune_Break_Shockwave`
  - 수호(`Guard`): `/Game/RA/Rune/Guard/DA_Rune_Guard`, `GE_Rune_Guard_Shield`, `GE_Rune_Guard_StaggerResist`, `BP_Rune_Guard_ShieldBurst`, `GA_Rune_Guard_ShieldBurst`, `GA_Rune_Guard_ShieldRegen`
  - 불꽃(`Fire`): `/Game/RA/Rune/Fire/DA_Rune_Fire`, `GE_Rune_Fire_Burn`, `BP_Rune_Fire_Field`, `BP_Rune_Fire_Explosion`
  - 돌풍(`Gust`): `/Game/RA/Rune/Gust/DA_Rune_Gust`, `BP_Rune_Gust_Knockback`
  - 벼락(`Lightning`): `/Game/RA/Rune/Lightning/DA_Rune_Lightning`, `GE_Rune_Lightning_Stun`, `BP_Rune_Lightning_Chain`
  - 흡혈(`Vampire`): `/Game/RA/Rune/Vampire/DA_Rune_Vampire`, `GE_Rune_Vampire_KillHeal`, `GE_Rune_Vampire_HitHeal`, `GE_Rune_Vampire_BloodCharge`, `GA_Rune_Vampire_BloodCharge`, `GE_Rune_Vampire_BloodConsume`
  - 플레이어: `/Game/RA/Player/BP_PlayerChar`(`DefaultOwnedTags` = `Team.Player`)
  - 테스트 009: `/Game/RA/Test/009_RuneEffects/DT_Test_RuneEffects_DummyStats`, `BP_Test_RuneEffects_Dummy`, `BP_Test_RuneEffects_Player`, `GM_Test_RuneEffects`, `Lvl_Test_RuneEffects`
- 동작 설명:
  - **시작 조건:** 캐릭터 초기화 시 `URuneCombatComp`가 장착 룬(`BaseRunes` + `RunTempRunes`) 중첩(1~3)을 계산하고, 전투·탐사 중 4개 룬 훅(`Event.Rune.BasicHit`, `ComboFinisherHit`, `RoomEnter`, `EnemyKill`) 또는 능력치 이벤트(`Event.Stat.ShieldBroken`, `Damaged`, `Overheal`)가 발생할 때 시작한다.
  - **처리 흐름:**
    1. `ACombatChar`가 `DefaultOwnedTags`(플레이어 `Team.Player`, 적 허수아비 `Team.Enemy`)를 붙이고, `URuneCombatComp`가 현재 중첩 단계의 `GrantedEffects`(파쇄 2·3중첩 `GE_Rune_Break_FinisherSpeed`, 수호 3중첩 `GE_Rune_Guard_StaggerResist`)와 `GrantedAbilities`(수호 2·3중첩 `GA_Rune_Guard_ShieldBurst`·`ShieldRegen`, 흡혈 3중첩 `GA_Rune_Vampire_BloodCharge`)를 레벨 = 중첩으로 부여한다.
    2. 4개 최초 발동 훅이 오면 `URuneCombatComp`가 `DA_Rune_*`의 `HookEffects`를 순서대로 확인해 `TargetTagRequirements`(`Team.Enemy`, 파쇄 벽 파괴만 예외)·`SourceTagRequirements`(흡혈 `Status.BloodCharge`)를 검사하고, `CT_Rune_Stack`에서 현재 중첩 레벨 값을 읽어 GE를 적용하고 효과 액터(`BP_Rune_*`)를 스폰한다.
    3. 효과 액터는 `ARuneBurstAct`(충격파·방어막 파괴 피해·화염 폭발), `ARuneFieldAct`(화염 장판, `OnFieldSized`에서 주황 디버그 구 2초 표시), `ARuneKnockbackAct`(돌풍 넉백 및 적/벽 충돌 연쇄), `ARuneChainAct`(벼락 연쇄 번개) 계약에 따라 `Team.Enemy` 대상에 `GE_Combat_Damage` 또는 `GE_Rune_Fire_Burn`을 적용한다.
    4. 후속 어빌리티(`URuneFollowUpGA`)는 능력치 이벤트를 받아 방어막 파괴 광역 피해(`ShieldBurst`), 피격 후 8초 대기 방어막 1회 재생성(`ShieldRegen`, `Event.Rune.RoomEnter`로 횟수 초기화), 초과 회복 시 혈기 축적(`BloodCharge`)을 처리한다.
    5. 흡혈 3중첩 3타 적중 시 `HookEffects` 순서대로 혈기 추가 피해 → `GE_Rune_Vampire_BloodConsume`(`Status.BloodCharge` 부여 GE 제거) → 3타 회복(`GE_Rune_Vampire_HitHeal`)이 실행되어 초과 회복 시 다시 혈기가 쌓인다.
  - **결과:** 중첩 수에 따라 추가 피해, 3타 공격 속도, 전방 충격파, 방어막 생성·파괴 피해·재생성·경직 저항, 화상 도트·장판·폭발, 넉백·연쇄·벽 충돌 2배 피해, 기절·연쇄 번개, 처치/3타 회복·혈기 버프가 적용되고 `showdebug abilitysystem`과 `LogRune`에서 확인할 수 있다.
  - **조정 위치:** 중첩별 모든 정량 수치는 `RA/Content/RA/Data/Rune/Stack.csv` 수정 후 `/Game/RA/Rune/CT_Rune_Stack` Reimport로 조정한다. 태그 조건·부채꼴 반각·장판 주기·연쇄 간격 등 비-CurveTable 설정은 `/Game/RA/Rune/<룬>/`의 각 `DA_Rune_*`·`BP_Rune_*`·`GA_Rune_*` 기본값에서 조정한다.
  - **제한:** 적 AI 및 처치 훅(`Event.Rune.EnemyKill`), 적의 플레이어 타격은 M2-4에서 구현되므로 수호 2·3중첩 파괴/재생성, 불꽃 3중첩 폭발, 흡혈 처치 회복, 기절/넉백/경직 저항의 AI 행동 제어는 M2-4 이후 실전 확인한다. 모든 에셋의 PIE 동작 확인은 사용자 확인 필요.
- 테스트 폴더:
  - 경로: `/Game/RA/Test/009_RuneEffects/`
  - 새로 만든 에셋: `DT_Test_RuneEffects_DummyStats`(체력 2000), `BP_Test_RuneEffects_Dummy`(`BP_Test_PlayerMoveCombo_Dummy` 복제, `Team.Enemy`), `BP_Test_RuneEffects_Player`(`BP_PlayerChar` 파생, `BaseRunes` = `DA_Rune_Break` ×3), `GM_Test_RuneEffects`, `Lvl_Test_RuneEffects`(`Lvl_Test_DungeonGrid` 복제, 입구 칸 중심 `(0,0,0)` 기준 정면 300 지점에 허수아비 3개 150 간격, 서쪽 벽 `-Y` 200 거리 1개, 단독 `(-300, 350)` 1개)
  - 재사용한 에셋: `/Game/RA/Player/PC_Player`, `/Game/RA/Player/BP_PlayerChar`(부모로만), `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine`
  - 확인 방법과 기대 결과: 본 요청서 위 "사용자 확인 절차" 1~6번 기준 (사용자 확인 필요)
- ★ 수치 근거:
  - `Break.ShockwaveDamage` (0/0/0.8), `Break.ShockwaveRadius` (0/0/450): 3중첩 3타 본체(+90%) 외 전방 45° 광역 추가 피해로, 망치 사거리보다 긴 450cm(칸 반폭 800cm의 약 절반)에 기본 공격력 80%를 주어 잡몹 정리 체감을 확보했다.
  - `Guard.BurstRadius` (0/350/350): 근접 적에게 방어막이 깨졌을 때 주변 근접 포위 적들을 모두 타격할 수 있는 350cm 반경으로 잡았다.
  - `Fire.BurnDamage` (0.1), `Fire.BurnDuration` (3), `Fire.BurnPeriod` (0.5): 0.5초마다 6틱 총 0.6배율 도트로, 1~2타 기본 공격마다 갱신되어도 과도하게 폭딜하지 않으면서 지속 피해를 체감하게 했다.
  - `Fire.FieldRadius` (150/225/225), `Fire.FieldDuration` (2/3/3): 1중첩 소형 장판(150cm, 2초)을 기준으로 README의 "2중첩 크기·지속시간 +50%" 규칙을 정확히 적용해 225cm·3초로 설정했다.
  - `Fire.ExplosionDamage` (0/0/1.0), `Fire.ExplosionRadius` (0/0/300): 화상 적 처치 시 기본 공격력 100% 광역 피해(300cm)로 연쇄 처치 보상을 분명히 했다.
  - `Gust.Distance` (350/350/550), `Gust.Duration` (0.25/0.25/0.3): 1~2중첩은 근접 적을 안전거리 밖으로 밀어내는 350cm/0.25초, 3중첩은 벽 충돌을 노리기 쉬운 550cm/0.3초로 차등을 두었다.
  - `Gust.CollisionDamage` (0/0.3/0.3): 연쇄 적 충돌 시 양쪽 0.3배율, 3중첩 벽 충돌 시 `WallMultiplier` 2가 곱해져 0.6배율이 되도록 파쇄 1중첩(+0.6)과 균형을 맞췄다.
  - `Lightning.ChainDamage` (0/0/0.5), `Lightning.ChainRadius` (0/0/600): 기절 대상 주변 2명에게 각 0.5배율(총 1.0배율)을 분산하며, 방 안 산개된 적에게도 닿도록 600cm 반경을 부여했다.
- Architecture.md에 반영한 내용: "블루프린트 연결 현황" 표에 `CT_Rune_Stack`, 룬 6종 DA·GE·BP·GA 전체, `BP_PlayerChar`의 `DefaultOwnedTags = Team.Player`, 테스트 `009_RuneEffects` 5개 에셋을 반영했다(시범 분담 예외 수정).
- 남은 문제: 없음. MCP로 모든 GE 컴포넌트(`TargetTags`, `TargetTagRequirements`, `RemoveOther`)와 `FScalableFloat` CurveTable 행 지정을 완료해 에디터 수동 작업 항목은 없으며, PIE 동작 확인(사용자 확인 절차 1~6)만 사용자 확인이 남아 있다.
