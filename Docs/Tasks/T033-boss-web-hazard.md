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
- [ ] `Build.bat -projectfiles` 후 `RAEditor Win64 Development` 빌드 성공 (결과 두 단계를 각각 보고)
- [ ] 수치가 하드코딩되지 않고 BP에서 수정 가능
- [ ] 특정 적·던전 이름이 코드에 없다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 018): 거미집 패턴 → 경로 표시(정사각형) → 그 자리에 장판 → 밟으면 감속, 벗어나면 곧 풀림, 장판 수명이 지나면 사라짐, 동시 개수 제한

## 에디터에서 해야 할 일
- (Claude가 통합 때) `BP_Enemy_GiantSpider_Web`(`AEnemyHazardAct`, 엔진 Plane + 반투명 머티리얼), `GA_Enemy_GiantSpider_Web`(`UEnemyHazardGA`, `TargetEffects` = 감속 GE, `bApplyEnemyDataAttack` = false), 보스 BP에 부여

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더: (Claude가 통합 때 만든다)
- Architecture.md에 반영할 내용:
- 남은 문제:
