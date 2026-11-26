# T016 적 공격 본문: 근접·돌진·투사체·반응 GA
- 마일스톤: M2-4
- 담당: Codex
- 브랜치: `feat-enemy-attack-code` (구조 PR `feat-enemy-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 7.1.1(적 5종 행동), `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정과 **적 5종 표**, 아래 "구조"의 헤더 주석(동작 계약)
- 동시 진행 가능: T014, T015 (`RACombat::IsValidAttackTarget` 본문은 T014, 선언은 이미 있다)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/GAS/Ability/EnemyAttackGA.h` / `Private/GAS/Ability/EnemyAttackGA.cpp` (생성자 태그·`GetAttackTarget` 구현됨)
- `RA/Source/RA/Public/GAS/Ability/EnemyMeleeGA.h` / `.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyChargeGA.h` / `.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyProjectileGA.h` / `.cpp` (`HandleProjectileHit` 구현됨)
- `RA/Source/RA/Public/Enemy/EnemyProjectileAct.h` / `Private/Enemy/EnemyProjectileAct.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyReactGA.h` / `.cpp`

## 할 일
1. **`UEnemyAttackGA`** — 클래스 주석의 공통 계약.
   - 쿨다운: `LastEndTime + Cooldown > GetWorld()->GetTimeSeconds()`면 `CanActivateAbility` false.
   - 방향: 목표가 있으면 `(목표 − 자신).GetSafeNormal2D()`, 없으면 액터 정면. `SetActorRotation(방향.Rotation())`, 컨트롤러가 `AAIController`면 `ClearFocus(EAIFocusPriority::Gameplay)`.
   - 몽타주: `ActorInfo->GetAnimInstance()->Montage_Play`(어빌리티 태스크 없이 간단히. 끝을 기다리지 않는다).
   - `ApplyHitToTarget`: `MakeOutgoingGameplayEffectSpec(DamageEffect, GetAbilityLevel())`에 `SetByCaller.DamageMultiplier` → 대상에 적용. `TargetEffects`·`SelfEffectsOnHit`는 `SetByCallerMagnitudes`를 모두 `SetSetByCallerMagnitude`로 넣는다.
   - 단계 타이머는 `PhaseTimer`(월드 타이머)로 한다. `EndAbility`에서 지운다.
2. **`UEnemyMeleeGA`** — 헤더 계약 1~3.
3. **`UEnemyChargeGA`** — 헤더 계약 1~3. `FRootMotionSource_ConstantForce`(Force = 방향 × ChargeDistance / ChargeDuration, Duration = ChargeDuration, `FinishVelocityParams.Mode` = SetVelocity 0)를 `ApplyRootMotionSource`로 걸고 ID를 기억했다가 `RemoveRootMotionSourceByID`. 접촉 판정은 `OverlapMultiByObjectType`(Pawn·WorldDynamic, 구) 0.02초 반복 타이머.
4. **`UEnemyProjectileGA`** — 헤더 계약 1~3. `SpawnActorDeferred<AEnemyProjectileAct>`(Owner·Instigator = 아바타).
5. **`AEnemyProjectileAct`** — 헤더 계약. 겹침은 `Collision->OnComponentBeginOverlap`, 벽은 `SetActorLocation(…, true, &Hit)`의 `Hit.bBlockingHit`. 주인(Instigator)은 무시.
6. **`UEnemyReactGA`** — 헤더 계약.

## 수정 가능한 파일
- `RA/Source/RA/Private/GAS/Ability/EnemyAttackGA.cpp`
- `RA/Source/RA/Private/GAS/Ability/EnemyMeleeGA.cpp`
- `RA/Source/RA/Private/GAS/Ability/EnemyChargeGA.cpp`
- `RA/Source/RA/Private/GAS/Ability/EnemyProjectileGA.cpp`
- `RA/Source/RA/Private/Enemy/EnemyProjectileAct.cpp`
- `RA/Source/RA/Private/GAS/Ability/EnemyReactGA.cpp`

## 데이터
- 없음. 공격별 수치는 각 GA BP 기본값(T018, Gemini).

## 완료 기준
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [x] 한 번의 공격(돌진 포함)이 같은 대상을 두 번 맞히지 않는다 (코드 검토)
- [x] 취소(경직·기절·사망)되면 돌진 루트 모션·타이머가 바로 정리된다 (코드 검토)
- [ ] 적의 공격이 다른 적(`Team.Enemy`)을 맞히지 않는다 (사용자 확인 필요, T018)

## 에디터에서 해야 할 일
- 없음. 공격 GA BP·투사체 BP는 T018(Gemini).

## 완료 보고 (수행자가 작성)
- 변경한 파일
  - `Private/GAS/Ability/`의 `EnemyAttackGA.cpp`, `EnemyMeleeGA.cpp`, `EnemyChargeGA.cpp`, `EnemyProjectileGA.cpp`, `EnemyReactGA.cpp`
  - `Private/Enemy/EnemyProjectileAct.cpp`
- 검증
  - Unreal Engine 5.8.4에서 `Build.bat -projectfiles`로 Visual Studio 프로젝트 파일 재생성 성공.
  - `RAEditor Win64 Development` 빌드 성공. 프로젝트 파일 생성과 빌드에서 기존 NarshaMCP 의존성 경고가 표시됐다.
- 동작 설명
  1. 적 공격 GA가 활성화되면 공통 GA가 행동 차단 태그와 쿨다운을 검사하고, 공격을 커밋한 뒤 시작 순간의 수평 방향으로 회전한다. AI의 Gameplay Focus를 지우고 설정된 몽타주와 BP 시작 이벤트를 실행한다.
  2. 준비 시간이 끝나면 근접은 구 스윕, 돌진은 수평 루트 모션과 접촉 오버랩, 원거리는 직선 투사체의 스윕 이동으로 판정한다. 돌진은 시간·벽·첫 명중 설정에 따라 멈추고, 투사체는 벽·최대 거리·명중 제거 설정에 따라 사라진다.
  3. `RACombat::IsValidAttackTarget`을 통과한 대상에 피해 GE와 `TargetEffects`를, 공격자에 `SelfEffectsOnHit`를 적용한다. 근접과 돌진은 공격별 명중 기록으로, 투사체는 각 투사체의 이동 무시 목록으로 같은 대상에 대한 중복 명중을 막는다. 투사체는 발사 GA가 회복을 끝낸 뒤에도 해당 인스턴스가 유효하면 명중을 처리한다.
  4. 회복이 끝나거나 공격이 취소되면 타이머를 비우고 설정에 따라 몽타주를 멈춘 뒤 쿨다운을 시작한다. 돌진 취소는 접촉 타이머와 루트 모션도 정리한다.
  5. 별도 반응 GA는 BP에 지정한 GameplayEvent로 발동해, 횟수 제한 안에서 자신에게 `SelfEffect`를 적용하고 연출 이벤트를 보낸다.
- 조정 위치
  - T018 공격 GA BP의 클래스 기본값에서 `WindupTime`, `RecoveryTime`, `Cooldown`, 피해·추가 효과, 판정 범위와 돌진 거리·시간을 설정한다. 돌진 몽타주는 이동을 수평 루트 모션 소스가 담당하도록 제자리 애니메이션을 사용한다.
  - 투사체 BP에서 `Speed`, `MaxDistance`, `CollisionRadius`, `bDestroyOnHit`를 설정한다. 대상 충돌 컴포넌트는 투사체 채널과 겹칠 수 있어야 하고 `Generate Overlap Events`가 켜져 있어야 한다.
  - 반응 GA BP에서 `AbilityTriggers`, `SelfEffect`, `SelfEffectSetByCallers`, `MaxActivations`를 설정한다.
- 테스트 폴더
  - 테스트 없음: 에셋·테스트 폴더는 T018.
  - T014·T015 통합 및 T018 에셋 연결 후 사용자 PIE 확인. 같은 진영 적을 공격 경로에 두고 체력·추가 효과가 바뀌지 않는지 확인한다. 플레이어가 돌진 범위에 계속 남아 있어도 공격 한 번당 한 번만 맞아야 하며, 돌진 도중 경직을 걸면 돌진과 접촉 판정이 멈춰야 한다.
- Architecture.md에 반영할 내용
  - 통합 시 알려진 제한에서 T016 본문 완료를 반영한다. 투사체 역할에 각 투사체의 중복 판정 방지와 GA 종료 후 명중 처리를 덧붙인다.
- 남은 문제
  - 실제 같은 진영·사망 필터는 T014의 공용 함수 구현에 의존한다. 적 AI의 행동 차단과 취소 연결에는 T015 통합이 필요하다. 기능 동작은 T018에서 사용자 확인이 필요하다.
