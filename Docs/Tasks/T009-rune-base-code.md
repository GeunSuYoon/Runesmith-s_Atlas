# T009 룬 기반 본문: 중첩 단계 부여·효과 액터 발동·능력치 이벤트·후속 GA
- 마일스톤: M2-1
- 담당: Codex
- 브랜치: `feat-rune-base-code` (구조 PR `feat-rune-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 5장·8.1, `Docs/Rules/Architecture.md`의 "룬 후속 효과: 효과 액터 + 후속 GA + 능력치 이벤트" 결정과 6종 매핑 표, 아래 "구조"의 헤더 주석(동작 계약)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/RuneDefinitionDA.h` (`FRuneHookEffect`의 `SourceTagRequirements`·`SpawnEffectActor`·`SpawnAt`, `FRunePassiveEffect`, `FRuneStackLevel::GrantedEffects`·`GrantedAbilities`)
- `RA/Source/RA/Public/Component/RuneCombatComp.h` (`RefreshStackGrants`·`RemoveStackGrants`, 핸들 배열)
- `RA/Source/RA/Public/GAS/StatAttrSet.h` (`FinisherAttackSpeed`, `Healing`, `PostAttributeChange`, `PeakShield`, `UpdateShieldedTag`, `SendStatEvent`)
- `RA/Source/RA/Public/GAS/Effect/StatDamageEC.h` (고정 피해 공식)
- `RA/Source/RA/Public/GAS/Ability/ComboAttackGA.h` (`ApplyStepPlayRate`)
- `RA/Source/RA/Public/Character/CombatChar.h` (`DefaultOwnedTags`)
- `RA/Source/RA/Public/GAS/Ability/RuneFollowUpGA.h` + 빈 `Private/GAS/Ability/RuneFollowUpGA.cpp`
- 참고만(본문은 T010): `RA/Source/RA/Public/Rune/RuneEffectAct.h` — `ARuneEffectAct::SpawnRuneEffect`와 `FRuneEffectContext`를 호출·채우기만 한다.

선언과 시그니처는 바꾸지 않는다. 바꿔야 하면 먼저 보고한다(AGENTS.md 4장).

## 할 일
각 헤더 주석의 "동작 계약"이 기준이다. 요약:

1. **`URuneCombatComp`** (`RuneCombatComp.cpp`)
    - `RebuildStacks`에서 태그 처리 뒤 `RefreshStackGrants(ASC)`를 부른다. `RefreshStackGrants`는 먼저 `RemoveStackGrants`로 이전 것을 떼고, 룬마다 현재 중첩의 `FRuneStackLevel`에서
        - `GrantedEffects`: `MakeOutgoingSpec(Effect, 레벨 = 중첩)`, 컨텍스트 소스 오브젝트 = 룬 정의, `SetByCallerValues`를 레벨로 읽어 넣고 자신에게 적용 → 핸들을 `AppliedPassiveEffects`에 기억
        - `GrantedAbilities`: `FGameplayAbilitySpec(클래스, 레벨 = 중첩, INDEX_NONE, SourceObject = 룬 정의)`로 `GiveAbility` → 핸들을 `GrantedAbilityHandles`에 기억
    - `RemoveStackGrants`: 기억한 GE를 `RemoveActiveGameplayEffect`, 어빌리티를 `ClearAbility`하고 배열을 비운다. `EndPlay`에서도 부른다.
    - `ApplyHookEffect`를 헤더 주석의 "HookEffect 적용 순서" 1~4대로 바꾼다. `SourceTagRequirements`는 주인 ASC의 태그로, `TargetTagRequirements`는 **Target 값과 상관없이 훅 대상(Payload.Target)** 의 ASC 태그로 확인한다(기존 코드는 GE 대상으로 확인하므로 바뀐다). 효과 액터 위치: `SpawnAt = Owner`면 주인 위치·주인 정면 회전, `HookTarget`이면 대상 위치·(주인 → 대상) 수평 방향 회전(대상이 없으면 놓지 않는다). `FRuneEffectContext`는 SourceASC, Rune, Stack, TargetActor = Payload.Target, EventMagnitude, SetByCallerMagnitudes(배율 곱한 값)를 채운다. GE와 액터 중 하나라도 처리했으면 true.
    - 발동 로그(`LogRune`)에 놓은 효과 액터 클래스도 남긴다.
2. **`UStatAttrSet`** (`StatAttrSet.cpp`)
    - `Damage` 처리: 최종 피해 > 0이면 `Event.Stat.Damaged`(Instigator = `Data.EffectSpec.GetContext().GetInstigator()`, EventMagnitude = 피해량). 방어막이 이번 피해로 0보다 큰 값에서 0이 되면 `Event.Stat.ShieldBroken`(EventMagnitude = `PeakShield`) 후 `PeakShield = 0`.
    - `Healing` 처리: `Healing` 값을 읽고 0으로 되돌린 뒤, 체력을 `min(Health + 회복, MaxHealth)`로 올리고, 넘친 양 > 0이면 `Event.Stat.Overheal`(EventMagnitude = 넘친 양).
    - `Shield`가 바뀌는 모든 경로(`PostGameplayEffectExecute`, `PostAttributeChange`)에서 `PeakShield = max(PeakShield, Shield)`(0에서 올라갈 때 새로 시작)와 `UpdateShieldedTag`를 맞춘다. `State.Shielded`는 소유 ASC의 루스 태그 개수를 0/1로 맞춘다(중복으로 쌓지 않는다).
    - `PreAttributeChange`에서 `FinisherAttackSpeed`는 0 이상으로 자른다.
    - `SendStatEvent`: `UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetOwningActor(), 태그, Payload)` (Target = 자기 액터).
3. **`UStatDamageEC`** (`StatDamageEC.cpp`): 헤더 공식대로 `SetByCaller.Damage`를 더한다. Damage만 있고 DamageMultiplier가 없으면 배율 0.
4. **`UComboAttackGA`** (`ComboAttackGA.cpp`): `ApplyStepPlayRate`를 구현하고, 첫 타 재생 직후와 다음 타로 넘어갈 때(섹션 점프) 부른다. 재생 속도는 `UAnimInstance::Montage_SetPlayRate(무기 몽타주, 속도)`.
5. **`ACombatChar`** (`CombatChar.cpp`): `InitializeAbilitySystem`에서 `InitAbilityActorInfo` 직후 `DefaultOwnedTags`를 루스 태그로 붙인다.
6. **`URuneFollowUpGA`** (`RuneFollowUpGA.cpp`): 헤더 계약 1~4. 대기는 `UAbilityTask_WaitDelay` 대신 월드 타이머(`DelayTimerHandle`)로 해도 된다. 리셋 이벤트는 `AddGameplayEventTagContainerDelegate`로 듣고 해제한다. 효과 액터는 `ARuneEffectAct::SpawnRuneEffect`로 놓는다(본문은 T010, 이 작업에서는 호출만).

## 수정 가능한 파일
- `RA/Source/RA/Private/Component/RuneCombatComp.cpp`
- `RA/Source/RA/Private/GAS/StatAttrSet.cpp`
- `RA/Source/RA/Private/GAS/Effect/StatDamageEC.cpp`
- `RA/Source/RA/Private/GAS/Ability/ComboAttackGA.cpp`
- `RA/Source/RA/Private/Character/CombatChar.cpp`
- `RA/Source/RA/Private/GAS/Ability/RuneFollowUpGA.cpp`
- 이 요청서의 "완료 보고" 칸

## 데이터
- 이 작업은 데이터를 만들지 않는다. 수치는 모두 `URuneDefinitionDA`·GE·`URuneFollowUpGA` 블루프린트 기본값(T012)에서 온다. 코드에 룬 이름·수치를 적지 않는다.

## 완료 기준
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 수치·룬 이름이 코드에 하드코딩되지 않음
- [ ] 기존 파쇄 1중첩(3타 추가 피해 + 금 간 벽 파괴)이 그대로 동작한다 (`Lvl_Test_RuneBreakWall`, 사용자 확인 필요)
- [x] 스택이 바뀌면 `GrantedEffects`·`GrantedAbilities`가 새 단계 것으로 바뀌고, 출정 끝(임시 룬 비우기)에 이전 단계 것이 남지 않는다 (코드 검토)
- [x] 능력치 이벤트 3종이 계약대로 나간다 (코드 검토, 동작은 T012 테스트에서 사용자 확인)

## 에디터에서 해야 할 일
- 없음. 에셋과 테스트 폴더는 T012(Gemini)가 만든다.

## 완료 보고 (수행자가 작성)

- 프로젝트 파일 재생성은 UE 5.8.4의 `Build.bat -projectfiles`로 성공했다. Visual Studio 2022의 .NET 10 C# 프로젝트 지원 경고가 있었다.
- `RAEditor Win64 Development` 빌드에 성공했다. NarshaMCP 플러그인 의존성 경고가 있었다.
- 변경한 파일은 `RuneCombatComp.cpp`, `StatAttrSet.cpp`, `StatDamageEC.cpp`, `ComboAttackGA.cpp`, `CombatChar.cpp`, `RuneFollowUpGA.cpp`와 이 요청서다.
- 시작 조건은 캐릭터 초기화, 영구·임시 룬 변경, 4개 룬 훅 또는 GAS의 피해·회복 처리다.
- 처리 흐름
    1. `ACombatChar`가 시작 태그와 능력치를 초기화한다. 이어 `URuneCombatComp`가 현재 중첩을 계산해 이전 단계의 부여분을 회수하고 새 단계의 태그·지속 GE·어빌리티를 부여한다.
    2. 룬 훅이 오면 `URuneCombatComp`가 주인과 훅 대상의 태그를 확인하고 중첩과 이벤트 크기로 수치를 계산한다. 유효한 GE를 적용한 뒤 설정된 효과 액터의 스폰을 요청한다.
    3. `UStatDamageEC`가 공격력 배율과 고정 피해를 합산하고 피해 감소를 적용한다. `UStatAttrSet`은 방어막과 체력을 갱신한 뒤 피해량·깨진 방어막의 최고치·초과 회복량을 해당 이벤트로 알린다.
    4. `URuneFollowUpGA`는 트리거와 실행 한도를 확인해 즉시 또는 대기 후 GE를 적용하거나 효과 액터의 스폰을 요청한다. 대기와 실행 횟수는 설정된 이벤트로 초기화된다. 단계 해제 시 구독과 대기 타이머가 정리된다.
    5. `UComboAttackGA`는 몽타주 시작과 섹션 전환 때 해당 타의 재생 속도를 갱신한다. 피니시에는 `FinisherAttackSpeed`가 적용된다.
- 결과로 현재 룬 단계의 효과와 후속 GA가 적용된다. 임시 룬을 비우면 영구 룬 기준으로 다시 적용된다. 전투 중에는 방어막 태그, 체력, 피니시 재생 속도가 갱신된다.
- 조정 위치는 룬 정의 에셋의 `StackLevels`·`HookEffects`, 후속 GA 블루프린트의 트리거·대기·횟수·GE·액터 설정, 캐릭터 기본값의 `DefaultOwnedTags`와 `InitStatsTable`이다.
- 테스트 없음. 신규 에셋 통합은 T012의 `Content/RA/Test/009_RuneEffects`에서 확인한다. 기존 `Content/RA/Test/004_RuneBreakWall/Lvl_Test_RuneBreakWall`에서 콤보 3타로 추가 피해와 금 간 벽 파괴를 확인하는 것은 사용자 확인이 남았다.
- Architecture.md에는 룬 기반 및 후속 GA 본문이 구현됐다는 상태와, 초기 스탯을 룬 중첩 부여 전에 적용한다는 순서를 반영하면 된다.
- 효과 액터 실제 스폰은 T010 본문에 의존한다. 신규 룬 효과와 능력치 이벤트의 플레이 확인은 T012 에셋 연결 후 진행한다.
