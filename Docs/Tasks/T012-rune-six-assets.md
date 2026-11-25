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
- [ ] 모든 블루프린트·위젯 컴파일 성공, 에디터 로그에 이 에셋들의 경고·오류 없음
- [ ] GE·BP에 숫자가 직접 들어가지 않고 `CT_Rune_Stack` 행을 가리킨다
- [ ] 아래 사용자 확인 절차 작성. 동작 확인 항목은 "사용자 확인 필요"로 남긴다
- [ ] 에디터 정상 종료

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
- 동작 설명: (AGENTS.md 6장 "동작 설명")
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과)
- ★ 수치 근거:
- Architecture.md에 반영한 내용:
- 남은 문제:
