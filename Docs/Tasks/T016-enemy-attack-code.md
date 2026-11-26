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
- [ ] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [ ] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [ ] 한 번의 공격(돌진 포함)이 같은 대상을 두 번 맞히지 않는다 (코드 검토)
- [ ] 취소(경직·기절·사망)되면 돌진 루트 모션·타이머가 바로 정리된다 (코드 검토)
- [ ] 적의 공격이 다른 적(`Team.Enemy`)을 맞히지 않는다 (사용자 확인 필요, T018)

## 에디터에서 해야 할 일
- 없음. 공격 GA BP·투사체 BP는 T018(Gemini).

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 에셋·테스트 폴더는 T018
- Architecture.md에 반영할 내용:
- 남은 문제:
