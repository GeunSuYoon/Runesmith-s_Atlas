# T014 공용 전투 본문: 피격 반응·히트 스톱·팀 필터·마지막 공격자
- 마일스톤: M2-4
- 담당: Codex
- 브랜치: `feat-hit-react-code` (구조 PR `feat-enemy-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 3장·5장, `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정, 아래 "구조"의 헤더 주석(동작 계약)
- 동시 진행 가능: T015, T016 (수정 파일이 겹치지 않는다)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Component/HitReactComp.h` / `Private/Component/HitReactComp.cpp` (생성자 기본 태그·`IsInvincible`·`GetOwnerASC`는 구현됨)
- `RA/Source/RA/Public/Subsystem/HitStopSubsys.h` / `Private/Subsystem/HitStopSubsys.cpp`
- `RA/Source/RA/Public/GAS/RACombatUtils.h` / `Private/GAS/RACombatUtils.cpp`
- `RA/Source/RA/Public/Character/CombatChar.h` (`HitReactComp`, `GetLastDamageInstigator`, `LastDamageInstigator`)
- `RA/Source/RA/Public/GAS/Ability/ComboAttackGA.h` (`bIgnoreSameTeam`, 클래스 주석의 진영·피니시 항목)
- 이미 구현됨(고치지 않는다): `UStatAttrSet`이 `Event.Stat.Damaged`의 `InstigatorTags`에 피해 GE 에셋 태그를 넣는다. `UStatDamageEC`가 `State.Invincible`이면 피해 0.

## 할 일
1. **`UHitReactComp`** — 헤더 동작 계약 1~8을 구현한다.
   - `BeginPlay`: 주인 ASC `GenericGameplayEventCallbacks.FindOrAdd(RATags::Event_Stat_Damaged).AddUObject(this, &UHitReactComp::OnDamaged)`. `EndPlay`에서 해제하고 타이머를 지우며 메시를 보이게 되돌린다.
   - 경직·무적 태그는 `SetLooseGameplayTagCount(태그, 1/0)`로 개수를 1로 유지한다(`bStaggerTagAdded`·`bInvincibleTagAdded`).
   - 밀림: `UCharacterMovementComponent::ApplyRootMotionSource`에 `FRootMotionSource_ConstantForce`(수평 힘 = 방향 × PushDistance / PushDuration, Duration = PushDuration, `AccumulateMode` Override, 끝나면 속도 유지 없음). 주인이 `ACharacter`가 아니면 생략.
   - 몽타주: `ACharacter::GetMesh()->GetAnimInstance()->Montage_Play(HitMontage, HitMontagePlayRate)`.
   - 깜빡임: `BlinkInterval` 반복 타이머로 `GetMesh()->SetVisibility(!현재, true)`. 무적이 끝나면 타이머를 지우고 `SetVisibility(true, true)`.
2. **`UHitStopSubsys`** — 헤더 계약. `UGameplayStatics::SetGlobalTimeDilation`, `FTSTicker::GetCoreTicker().AddTicker`. 끝 시각은 `FPlatformTime::Seconds()`.
3. **`RACombat`** — `IsSameTeam`: 부모 태그 `FGameplayTag::RequestGameplayTag("Team")` 아래 태그를 두 ASC에서 모아(`GetOwnedGameplayTags().Filter`) 겹치면 true. `IsValidAttackTarget`: 헤더 계약.
4. **`ACombatChar::OnHealthChanged`** — `Data.NewValue < Data.OldValue`이고 `Data.GEModData`가 있으면 `LastDamageInstigator = Data.GEModData->EffectSpec.GetContext().GetOriginalInstigator()`. 기존 사망 처리보다 **먼저** 둔다.
5. **`UComboAttackGA::PerformHit`** — 맞은 대상의 ASC를 구한 뒤 `RACombat::IsValidAttackTarget(SourceASC, TargetASC, bIgnoreSameTeam)`가 false면 건너뛴다(피해·룬 훅 둘 다). `Step.bIsFinisher`면 피해 스펙에 `Spec.Data->AddDynamicAssetTag(RATags::Effect_Hit_Finisher)`를 붙이고, 적용 뒤 맞은 액터에 `Event.Hit.Finisher`(Instigator = Avatar, Target = 맞은 액터)를 `SendGameplayEventToActor`로 보낸다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Component/HitReactComp.cpp`
- `RA/Source/RA/Private/Subsystem/HitStopSubsys.cpp`
- `RA/Source/RA/Private/GAS/RACombatUtils.cpp`
- `RA/Source/RA/Private/Character/CombatChar.cpp`
- `RA/Source/RA/Private/GAS/Ability/ComboAttackGA.cpp`

## 데이터
- 없음. 수치는 모두 `UHitReactComp`의 `EditDefaultsOnly` 프로퍼티(BP 기본값)이고 에셋은 T017이 넣는다.

## 완료 기준
- [ ] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [ ] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [ ] 기본값(모두 0)인 `UHitReactComp`는 아무 동작도 하지 않는다 (코드 검토)
- [ ] 무적·깜빡임이 끝나면 메시가 항상 보인다(중간에 다시 맞아도, 액터가 사라져도) (코드 검토)
- [ ] 히트 스톱이 겹쳐도 끝나면 원래 전역 배율로 돌아온다 (코드 검토)
- [ ] 플레이어 콤보가 `Team.Player` 대상을 맞히지 않고, 금 간 벽·허수아비(진영 없음)는 그대로 맞는다 (사용자 확인 필요, T017 테스트 011)

## 에디터에서 해야 할 일
- 없음. 피격 반응 수치·몽타주·테스트 폴더는 T017(Gemini)이 넣는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 에셋·테스트 폴더는 T017
- Architecture.md에 반영할 내용:
- 남은 문제:
