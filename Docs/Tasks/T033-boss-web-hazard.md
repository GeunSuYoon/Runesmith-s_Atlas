# T033 거대 거미 거미집 패턴 (바닥 장판 공격)
- 마일스톤: M3-1
- 담당: Codex
- 브랜치: feat-m3-1-boss-web
- 먼저 읽을 것: README.md 7.1.1(광산 거대 거미), Docs/Rules/Architecture.md "적 기반·피격 반응·AI (M2-4)"·"보스·의뢰 (M3-1)", `RA/Source/RA/Public/GAS/Ability/EnemyAttackGA.h`, `EnemyProjectileGA.h/.cpp`(같은 계열 구현 예시), `GAS/RACombatUtils.h`

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/GAS/Ability/EnemyHazardGA.h` / `Private/GAS/Ability/EnemyHazardGA.cpp` — `UEnemyHazardGA`(`UEnemyAttackGA` 파생). 본문은 빈 자리(`// T033`)
- `RA/Source/RA/Public/Enemy/EnemyHazardAct.h` / `Private/Enemy/EnemyHazardAct.cpp` — `AEnemyHazardAct`. 생성자의 컴포넌트 생성만 들어 있다
- 선언·시그니처·UPROPERTY는 바꾸지 않는다. 동작 계약은 각 헤더 주석에 있다.

## 할 일
1. `UEnemyHazardGA` 본문 (헤더 "동작 계약" 그대로)
   - `StartAttack`: `WindupTime` 타이머(`PhaseTimer` 재사용) → `EndWindup()` → `SpawnHazards()` → `RecoveryTime` 타이머 → `FinishAttack()`. 다른 파생 클래스(`UEnemyMeleeGA`·`UEnemyProjectileGA`)의 타이머·`IsActive` 확인 방식을 따른다.
   - `GetCastDistance`: `GetLockedAttackLength() >= 0`이면 그 값, 아니면 지금 목표 수평 거리(`GetAttackTarget()`), 목표가 없으면 `CastRange`. 결과를 `[0, CastRange]`로 자른다.
   - `GetTelegraphShape`: `HazardClass` 기본 객체의 `GetRadius()`를 R이라 할 때 `OutStart = max(0, D − R)`, `OutLength = 2R`, `OutWidth = 2R`(D = `GetCastDistance()`), true. `HazardClass`가 없으면 false.
   - `SpawnHazards`: 첫 자리 = 아바타 위치 + `GetAttackDirection()` × D, Z = 캡슐 바닥. 나머지는 첫 자리 중심 `HazardScatterRadius` 원 안 무작위(`FMath::RandPointInCircle` 등). `SpawnActorDeferred` → `InitializeHazard(주인 ASC, TargetEffects, HazardLifeSpanOverride)` → `FinishSpawning`. `ActiveHazards`에서 무효를 지우고, 수가 `MaxActiveHazards`(> 0)를 넘으면 오래된 것부터 `Destroy`.
2. `AEnemyHazardAct` 본문 (헤더 "동작 계약" 그대로)
   - 생성자: `Area` 충돌 = QueryOnly, 모든 채널 Ignore, Pawn만 Overlap, `SetGenerateOverlapEvents(true)`.
   - `InitializeHazard`·`BeginPlay`(반지름·메시 배율·수명·즉시 Pulse·주기 타이머)·`EndPlay`(타이머 정리)·`Pulse`·`IsValidHazardTarget`.
   - 효과 적용은 주인 ASC의 `MakeOutgoingSpec`(컨텍스트 Instigator = 주인 아바타) → `SetSetByCallerMagnitude` → `ApplyGameplayEffectSpecToTarget`. `UEnemyAttackGA::ApplyHitToTarget`의 `TargetEffects` 적용 코드를 참고한다.
   - 같은 대상이 한 Pulse에서 두 번 걸리지 않게 한다(겹친 컴포넌트가 여럿일 수 있다).
3. 로그: `LogTemp` 대신 기존 적 로그 방식(`[EnemyAI]` 접두사, `UE_LOG(LogRA, ...)` 등 파일에서 쓰는 것)을 따른다. 스폰·Pulse 대상 수 정도만.

## 수정 가능한 파일
- `RA/Source/RA/Private/GAS/Ability/EnemyHazardGA.cpp`
- `RA/Source/RA/Private/Enemy/EnemyHazardAct.cpp`

## 데이터
- 수치(반지름·수명·주기·장판 수·흩어짐·최대 거리·동시 개수, 감속 GE의 `SetByCaller.Duration`)는 모두 BP 기본값이다. 코드에 상수를 두지 않는다(T035 Gemini가 값을 정한다).
- 감속 효과는 기존 `GE_Enemy_WebSpider_Slow`(`Status.Slow`, `SetByCaller.Duration`)를 GA의 `TargetEffects`로 재사용한다.

## 완료 기준
- [x] `Build.bat -projectfiles` 후 `RAEditor Win64 Development` 빌드 성공 (결과 두 단계를 각각 보고)
- [x] 수치가 하드코딩되지 않고 BP에서 수정 가능
- [x] 특정 적·던전 이름이 코드에 없다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 018): 거미집 패턴 → 경로 표시(정사각형) → 그 자리에 장판 → 밟으면 감속, 벗어나면 곧 풀림, 장판 수명이 지나면 사라짐, 동시 개수 제한

## 에디터에서 해야 할 일
- (Claude가 통합 때) `BP_Enemy_GiantSpider_Web`(`AEnemyHazardAct`, 엔진 Plane + 반투명 머티리얼), `GA_Enemy_GiantSpider_Web`(`UEnemyHazardGA`, `TargetEffects` = 감속 GE, `bApplyEnemyDataAttack` = false), 보스 BP에 부여

## 완료 보고 (수행자가 작성)
- 변경한 파일: `EnemyHazardGA.cpp`, `EnemyHazardAct.cpp`, `EnemyHazardGA.h`.
- 예외 수정: 공통 공격 클래스는 예고 사각형의 길이를 저장한다. 사용자 승인으로 `EnemyHazardGA.h`에 비공개 `LockedCastDistance`를 추가했다. 조준 고정 시 목표 거리와 예고 길이를 따로 저장하며, 목표가 장판 반지름보다 가까울 때도 사각형 중심이 첫 장판 위치와 일치한다.
- 동작 설명: 적 AI가 패턴을 선택하면 공통 공격 클래스가 조준을 고정하고 첫 장판의 정사각형을 표시한다. 준비와 공격 전 딜레이가 끝나면 `UEnemyHazardGA`가 잠긴 목표 거리에서 첫 장판을 생성하고, 추가 장판을 그 주변에 흩뿌린다. 동시 제한을 넘으면 가장 오래된 장판을 제거한다. `AEnemyHazardAct`는 생성 즉시 그리고 설정된 주기마다 유효한 대상의 ASC에 효과를 적용한다. 주인이 사망하거나 제거되면 효과 적용이 멈추고 장판은 수명에 따라 사라진다. 어빌리티는 회복과 공격 후 딜레이가 끝나면 종료된다.
- 조정 위치: GA BP의 `HazardClass`, `HazardCount`, `HazardScatterRadius`, `CastRange`, `MaxActiveHazards`, `HazardLifeSpanOverride`, 준비·회복과 전후 딜레이, `TargetEffects`의 `SetByCaller.Duration`. 장판 BP의 `Radius`, `LifeSpan`, `PulseInterval`, `MeshBaseSize`. 감속 갱신을 위해 지속 시간을 Pulse 주기보다 조금 길게 설정한다.
- 프로젝트 파일 재생성: UE 5.8.4 `Build.bat -projectfiles` 성공.
- RAEditor 빌드: UE 5.8.4 UnrealBuildTool `RAEditor Win64 Development` 성공. 첫 빌드에서 확인한 일회성 타이머 인수 누락을 수정한 뒤 컴파일·링크를 통과했다.
- 테스트 폴더: Claude 통합 시 `Content/RA/Test/018_BossQuest/`에 `Lvl_Test_BossQuest`, `GM_Test_BossQuest`를 만든다(경로 제안). 기존 던전용 플레이어 폰·PC와 `/Game/RA/Enemy/Common/BP_EnemyTelegraphAct`, `/Game/RA/Enemy/WebSpider/GE_Enemy_WebSpider_Slow`를 재사용한다. 새 장판 BP·공격 GA를 보스에 연결하고 GA의 `bApplyEnemyDataAttack`, `bReaimAfterWindup`을 끈다. 플레이어의 Pawn 충돌 컴포넌트에 Overlap 이벤트가 켜져 있는지 확인한다.
- 사용자 확인(PIE): 보스의 거미집 시전을 유도하고 예고 중 옆으로 이동한다. 일반 거리와 반지름보다 가까운 거리에서 모두 사각형 중심에 첫 장판이 생기는지 확인한다. 장판 안에서 감속이 갱신되고 밖에서는 설정한 효과 지속 시간 내에 해제되는지 확인한다. 여러 차례 시전해 오래된 장판부터 제거되고 남은 장판이 수명 후 사라지는지 확인한다. 장판이 있는 동안 보스를 처치해 추가 감속 적용이 멈추는지 확인한다.
- Architecture.md에 반영할 내용: 조준 고정 시 사거리 제한을 적용한 목표 거리를 저장하고, 같은 거리를 예고 중심과 첫 장판 위치에 사용한다. 주인 사망 시 장판의 효과 적용이 중단된다.
- 남은 문제: Claude의 에디터 에셋 연결과 사용자 PIE 확인.
