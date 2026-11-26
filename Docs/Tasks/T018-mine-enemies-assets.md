# T018 광산 일반 적 5종 에셋: BP·능력치·공격 GA·드롭·EnemyTable·테스트 012
- 마일스톤: M2-4 (M2-G 적 수치 초안 포함)
- 담당: Gemini (Neon 모델)
- 브랜치: `feat-mine-enemies-assets` (**T017이 `main`에 머지된 뒤** `main`에서 만든다)
- 먼저 읽을 것: README.md 6.2·7.1.1, `AGENTS.md` 3장·6장·7장, `Docs/Rules/GenerateRules.md` 1.2·1.3·4장, `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정과 **적 5종 표**, "DataTable 원본은 CSV" 결정, T017 완료 보고, 헤더 `EnemyChar.h`·`EnemyAttackGA.h`·`EnemyMeleeGA.h`·`EnemyChargeGA.h`·`EnemyProjectileGA.h`·`EnemyProjectileAct.h`·`EnemyReactGA.h`·`EnemyDropRow.h`

> **역할 (시범 분담):** T017과 같다. C++ 코드는 고치지 않는다. `Architecture.md` "블루프린트 연결 현황" 표는 Gemini가 고친다(커밋 본문에 `예외 수정:`과 사유).

## 구조
- T017까지의 C++·에셋: `BB_Enemy`, `BT_Enemy_Chase`·`BT_Enemy_Orbit`·`BT_Enemy_Ranged`, `Lvl_OldMine` 내비 볼륨, `BP_PlayerChar` 피격 설정. BT 3종은 사용자가 에디터에서 만들어 main에 있다(구성은 `Architecture.md` 블루프린트 연결 현황). **BT는 고치지 말고 적 BP의 `BehaviorTree`에 지정만 한다.**
- 적 한 종 = `AEnemyChar` BP 하나 + 데이터. 코드에 적 이름이 없다.

## 에디터 MCP
- T017과 같다(에디터 정상 종료, PIE 금지, 사용자 개인 파일 건드리지 않음). GE 컴포넌트·ScalableFloat CurveTable 행 지정이 MCP로 안 되면 손 작업 목록으로 남긴다.

## 할 일

### 1. 수치 원본 (CSV → 에셋, Architecture "DataTable 원본은 CSV")
- 능력치: 종마다 `Content/RA/Data/Enemy/<이름>Stats.csv` → `DT_Enemy_<이름>_Stats`(`AttributeMetaData`, 행 `StatAttrSet.MaxHealth`·`Health`·`AttackPower`·`DamageReduction`·`MoveSpeed`). 값은 플레이어 `DT_Player_InitStats`·망치 피해 배율과 견줘 Gemini가 초안을 정하고 근거를 적는다(목표: 일반 적은 망치 3연타 1~2회에 죽고, 플레이어는 같은 적에게 8~12회 맞아야 죽는다).
- 적 GE 수치 CurveTable: `Content/RA/Data/Enemy/Stat.csv` → `/Game/RA/Enemy/CT_Enemy_Stat`(보간 Constant, 열 `1`). 행 예: `OreBeetle.ShellReduction` 0.5, `WebSpider.SlowRatio` 0.6(이동 속도 × 값), `MineBat.HitHeal` 1. GE 안에 숫자를 직접 적지 않는다.
- 드롭: 종마다 `Content/RA/Data/Enemy/<이름>Drop.csv` → `DT_Enemy_<이름>_Drop`(`FEnemyDropRow`: `ItemId` = `Item:<부산물>`, `Chance`, `MinCount`, `MaxCount`). 부산물 이름은 README 7.1.1(벌레 갑각 `BugCarapace`, 원석 껍질 `OreShell`, 박쥐 이빨 `BatFang`, 거미 다리 `SpiderLeg`, 질긴 거미줄 `ToughWeb`). 아이템 정의 에셋은 M2-5라 이름표만 넣는다.

### 2. 적 5종 (`Content/RA/Enemy/<이름>/`)
공통: 부모 `AEnemyChar`, 메시는 엔진 마네킹 재사용(크기 `ActorScale`·색으로 구분, 진짜 메시는 M2-E 사람 작업), `DefaultOwnedTags` = `Team.Enemy`, `InitStatsTable` = 1번 DT, `DropTable` = 1번 DT, `HitReactComp` = T017 적 기준값(종마다 조정 가능), 공격 GA의 `DamageEffect` = `GE_Combat_Damage`.

| 이름 | BP | BT·AI 수치 | 공격 GA (부모) | 그 밖 |
| :--- | :--- | :--- | :--- | :--- |
| `MineWorm` 광산 벌레 | `BP_EnemyMineWormChar` | `BT_Enemy_Chase`, `AttackRange` 500 | `GA_Enemy_MineWorm_Charge` (`UEnemyChargeGA`): `WindupTime` 0.6(웅크림), `ChargeDistance` 600, `ChargeDuration` 0.4, `RecoveryTime` 0.8, `Cooldown` 1.5 | 웅크림 연출은 BP `OnChargeWindup`(선택) |
| `OreBeetle` 광석 딱정벌레 | `BP_EnemyOreBeetleChar` | `BT_Enemy_Chase`, `AttackRange` 150, 낮은 `MoveSpeed` | `GA_Enemy_OreBeetle_Melee` (`UEnemyMeleeGA`) | `StartupEffects` = `GE_Enemy_OreBeetle_Shell`(Infinite, `DamageReduction` Add = CT `OreBeetle.ShellReduction`), `StartupAbilities`에 `GA_Enemy_OreBeetle_ShellBreak`(`UEnemyReactGA`, 트리거 GameplayEvent `Event.Hit.Finisher`, `SelfEffect` = `GE_Enemy_OreBeetle_ShellRemove`(Instant, RemoveOtherGameplayEffect: `GE_Enemy_OreBeetle_Shell`), `MaxActivations` 1) |
| `MineBat` 광산 박쥐 | `BP_EnemyMineBatChar` | `BT_Enemy_Chase`, `AttackRange` 450 | `GA_Enemy_MineBat_Charge` (`UEnemyChargeGA`): `WindupTime` 0.15, 빠른 돌진, `SelfEffectsOnHit` = `GE_Enemy_MineBat_HitHeal`(Instant, `Healing` Add = `SetByCaller.Magnitude`, GA 쪽 `SetByCallerMagnitudes`에 `SetByCaller.Magnitude` = 1) | 수치 1은 GA BP 기본값(에디터에서 수정 가능) |
| `MineSpider` 광산 거미 | `BP_EnemyMineSpiderChar` | `BT_Enemy_Orbit`, `AttackRange` 250 | `GA_Enemy_MineSpider_Slam` (`UEnemyChargeGA`): 짧은 몸통 박치기(`ChargeDistance` 250, `WindupTime` 0.3) | |
| `WebSpider` 거미줄 거미 | `BP_EnemyWebSpiderChar` | `BT_Enemy_Ranged`, `AttackRange` 800 | `GA_Enemy_WebSpider_Web` (`UEnemyProjectileGA`): `ProjectileClass` = `BP_Enemy_WebSpider_Web`(`AEnemyProjectileAct`, 흰 구체, `Speed` 900, `MaxDistance` 1000), `TargetEffects` = `GE_Enemy_WebSpider_Slow`(HasDuration `SetByCaller.Duration`, `MoveSpeed` Multiply = CT `WebSpider.SlowRatio`, 부여 태그 `Status.Slow`, 대상 기준 1중첩·시간 갱신) + `SetByCaller.Duration` 2 | |

### 3. 던전 배치
- `Content/RA/Data/01_OldMine/Enemy.csv` → `DT_Dungeon_OldMine_Enemy`(`FDungeonSpawnRow`: `ActorClass`, `Weight`). 5종 모두 넣는다(초안 비중: 벌레 3, 딱정벌레 2, 박쥐 2, 거미 2, 거미줄 거미 1). `DA_Dungeon_OldMine.EnemyTable`에 연결한다(지금 연결된 빈 테이블은 확인 후 대체. 기존 테이블에 원본을 붙이는 순서는 Architecture "DataTable 원본은 CSV").
- 격자 프리셋 CSV의 `EnemyCellChance`·`MinEnemiesPerCell`·`MaxEnemiesPerCell`이 너무 높거나 0이면 초안을 정한다(`GridPreset.csv` → Reimport).
- `DA_Dungeon_OldMine`의 `CombatRewardChance`(기본 0.5)·`bCombatRewardRoomsOnly`(false)는 그대로 둔다(바꾸면 근거 보고).

### 4. 테스트 012 `Content/RA/Test/012_MineEnemies/`
- `Lvl_Test_MineEnemies`: `Lvl_Test_HitReaction` 복제(던전 그리드·내비 볼륨 있음), GameMode Override = `GM_Test_MineEnemies`(Pawn `BP_PlayerChar`, PC `PC_Player` 재사용). 입구 칸 둘레에 5종을 한 마리씩 서로 떨어뜨려 배치한다(던전 배치 적도 함께 나온다).

## 수정 가능한 파일·에셋
- `Content/RA/Data/Enemy/`, `Content/RA/Enemy/<이름>/`, `Content/RA/Enemy/CT_Enemy_Stat`
- `Content/RA/Data/01_OldMine/Enemy.csv`·`GridPreset.csv`, `DT_Dungeon_OldMine_Enemy`·`DT_Dungeon_OldMine_GridPreset`, `DA_Dungeon_OldMine`(`EnemyTable`만)
- `Content/RA/Test/012_MineEnemies/`
- `Docs/Rules/Architecture.md`("블루프린트 연결 현황" 표만), `Docs/Milestones.md`(M2-G 상태), 이 요청서의 완료 기준·완료 보고

## 완료 기준
- [ ] 에셋 이름·위치가 GenerateRules 1.2·1.3·4장을 따른다. 수치가 CSV·CT·BP 기본값에 있고 GE 안에 숫자가 없다
- [ ] 에디터를 정상 종료했다
- [ ] (사용자 확인 필요) 테스트 012: 벌레가 잠깐 멈췄다 직선 돌진, 박쥐가 빠르게 돌진하고 맞히면 체력이 1 오른다(디버그 `showdebug abilitysystem`)
- [ ] (사용자 확인 필요) 딱정벌레는 1·2타 피해가 절반이고, 3타 피니시를 한 번 맞은 뒤에는 온전한 피해를 받는다
- [ ] (사용자 확인 필요) 거미는 플레이어 둘레(반경 200)를 60°씩 돌다가 쿨다운이 끝나면 박치기(`BT_Enemy_Orbit`). 거미줄 거미는 다가오면 거미줄을 쏘고(사거리 800), 350 안으로 들어가면 550 거리로 물러나며, 맞으면 2초 느려진다(`BT_Enemy_Ranged`)
- [ ] (사용자 확인 필요) `RuneSet Lightning`의 3타 기절, `RuneSet Gust` 넉백 중에는 적이 공격·이동하지 않는다
- [ ] (사용자 확인 필요) 적이 죽으면 부산물 구체가 떨어진다(줍기는 M2-5). `RuneSet Vampire` 상태로 처치하면 체력이 회복된다
- [ ] (사용자 확인 필요) 거점에서 옛 광산 출정: 칸마다 적 무리가 나오고, 내비를 따라 쫓아온다. 칸의 적을 모두 잡으면 확률로 3지선다가 뜬다

## 에디터에서 해야 할 일
- 위 "할 일" 전부(에디터 MCP). MCP로 안 되는 단계는 완료 보고에 손 작업 목록으로.

## 완료 보고 (수행자가 작성)
- 변경한 파일·에셋:
- 동작 설명: (AGENTS.md 6장 "동작 설명")
- 테스트 폴더: (경로 / 새로 만든 에셋 / 재사용한 에셋 / 확인 방법과 기대 결과)
- 수치 근거: (능력치·비중·확률 초안)
- Architecture.md에 반영할 내용:
- 남은 문제:
