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
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [x] 기본값(모두 0)인 `UHitReactComp`는 아무 동작도 하지 않는다 (코드 검토)
- [x] 무적·깜빡임이 끝나면 메시가 항상 보인다(중간에 다시 맞아도, 액터가 사라져도) (코드 검토)
- [x] 히트 스톱이 겹쳐도 끝나면 원래 전역 배율로 돌아온다 (코드 검토)
- [ ] 플레이어 콤보가 `Team.Player` 대상을 맞히지 않고, 금 간 벽·허수아비(진영 없음)는 그대로 맞는다 (사용자 확인 필요, T017 테스트 011)

## 에디터에서 해야 할 일
- 없음. 피격 반응 수치·몽타주·테스트 폴더는 T017(Gemini)이 넣는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일: 수정 가능 목록의 C++ 5개 파일과 이 요청서.
- Visual Studio 프로젝트 파일 재생성: UE 5.8.4 `Build.bat -projectfiles` 성공.
- 에디터 타깃 빌드: `RAEditor Win64 Development` 성공. 프로젝트 파일 생성 시 VS 2022의 .NET 10 C# 프로젝트 지원 안내가 표시됐고, 생성과 빌드에서 NarshaMCP 플러그인의 의존성 선언 경고가 표시됐다.
- 시작 조건: 콤보 타격 판정 또는 피해 GE가 보낸 `Event.Stat.Damaged`.
- 처리 흐름:
  1. `UComboAttackGA`는 `RACombat::IsValidAttackTarget`으로 자기 자신, 사망 대상, 같은 진영 대상을 거른다. 통과한 대상에 피해를 적용하고 공격자에게 룬 훅을 보낸다. 피니시 피해 스펙에는 `Effect.Hit.Finisher`를 붙이고, 적용 후 대상에게 `Event.Hit.Finisher`를 보낸다.
  2. `ACombatChar`는 피해로 줄어드는 체력의 원 공격자를 사망 처리 전에 기록한다. UE 5.8.4에서 피해 메타 속성 `Damage`에 소비된 GE 문맥은 후속 `Health` 변경에 전달되지 않으므로, 방어막을 초과하는 피해는 `Damage` 변경 콜백에서 기록한다. `Health`에 직접 적용되는 피해는 `OnHealthChanged`에서 기록한다.
  3. `UHitReactComp`는 사망과 무반응 피해 태그를 걸러 설정된 몽타주·경직·수평 밀림을 적용한다. 슈퍼 아머는 세 반응을 건너뛰고, 밀림 제외 태그는 밀림만 건너뛴다.
  4. `UHitStopSubsys`는 요청이 겹치면 더 낮은 배율과 더 늦은 종료 시각을 적용하고 실제 시간 기준으로 원래 배율을 복구한다. 피격 컴포넌트는 무적이 끝나거나 액터가 종료되면 태그와 타이머를 정리하고 메시 가시성을 복구한다.
- 결과: 설정된 캐릭터에 피격 연출·경직·밀림·무적이 적용된다. 진영이 없는 ASC 대상에는 피해와 룬 훅이 전달되며, 사망 처리에서 마지막 공격자를 읽을 수 있다.
- 조정 위치: 캐릭터 BP 기본값의 `HitReactComp`에서 `HitMontage`, `HitMontagePlayRate`, `StaggerDuration`, `CancelAbilityTags`, `PushDistance`, `PushDuration`, `SkipPushTags`, `SuperArmorTags`, `IgnoreDamageEffectTags`, `HitStopDuration`, `HitStopTimeDilation`, `InvincibleDuration`, `BlinkInterval`을 조정한다. 진영은 캐릭터 BP의 `DefaultOwnedTags`, 아군 타격 여부는 콤보 GA의 `bIgnoreSameTeam`에서 설정한다.
- 테스트 폴더: 테스트 없음. 에셋과 `Content/RA/Test/011_HitReaction/` 구성은 T017 범위다. 테스트 011에서 콤보 범위에 같은 진영 대상과 진영 없는 허수아비를 두고, 같은 진영 대상은 피해·룬 훅에서 제외되고 허수아비는 피격되는지 사용자가 확인한다.
- Architecture.md에 반영할 내용: 알려진 제한에서 T014의 공용 전투 빈 함수 항목을 해소 상태로 갱신하고, `ACombatChar` 설명에 `Damage` 콜백의 공격자 기록 경로를 추가한다.
- 제한: 피격 반응 수치·몽타주 연결은 T017, 사망 시 마지막 공격자를 사용하는 처치 훅은 T015 범위다. 사용자 PIE 확인이 남아 있다.
