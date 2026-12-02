# T036 타격·시각 피드백 재생과 연결
- 마일스톤: M3-2
- 담당: Codex
- 브랜치: feat-m3-2-feedback
- 먼저 읽을 것: README.md 3장, Docs/Rules/Architecture.md "타격 피드백·조작 안내·연출 (M3-2)", `RA/Source/RA/Public/Data/FeedbackData.h`, `RA/Source/RA/Public/Subsystem/FeedbackSubsys.h`, `RA/Source/RA/Public/Subsystem/GameOptionSubsys.h`

## 구조 (Claude가 미리 만든 파일)
- `Public/Data/FeedbackData.h` — `FImpactFeedback`(셰이크·나이아가라·사운드 한 묶음)
- `Public/Subsystem/FeedbackSubsys.h` / `Private/Subsystem/FeedbackSubsys.cpp` — `UFeedbackSubsys`. `Play`(정적)·`DoesSupportWorldType`은 이미 있고, `PlayFeedback`·`PlayCameraShake` 본문이 비어 있다
- `Public/Subsystem/GameOptionSubsys.h/.cpp` — 셰이크 켜기/끄기·배율 옵션(완성, 고치지 않는다)
- 피드백 칸(UPROPERTY)은 이미 선언했다: `FWeaponComboStep::ImpactFeedback`·`HitFeedback`, `UHitReactComp::ReactFeedback`, `ARuneEffectAct::StartFeedback`·`ApplyFeedback`, `UEnemyAttackGA::AttackFeedback`·`HitFeedback`, `AEnemyChar::DeathFeedback`, `UDodgeGA::DodgeFeedback`, `ACrackedWallAct::BreakFeedback`. 각 칸의 주석이 재생 시점·위치다.
- 선언·시그니처·UPROPERTY는 바꾸지 않는다.

## 할 일
1. `UFeedbackSubsys::PlayFeedback`·`PlayCameraShake` 본문 — 헤더 "동작 계약" 그대로.
   - 나이아가라: `UNiagaraFunctionLibrary::SpawnSystemAtLocation`(`NiagaraFunctionLibrary.h`, 모듈 Niagara는 이미 의존성에 있음). 자동 파괴.
   - 사운드: `UGameplayStatics::PlaySoundAtLocation`.
   - 셰이크: `UGameOptionSubsys::Get(this)`가 없거나 꺼져 있으면 건너뜀. `UGameplayStatics::GetPlayerController(World, 0)` → `PlayerCameraManager->StartCameraShake(Class, Scale × 옵션 배율)`. `MaxDistance` 판정은 `GetPlayerPawn(World, 0)` 위치와의 거리.
2. 각 칸 재생 연결 — 모두 `UFeedbackSubsys::Play(this 또는 아바타, 칸, 위치, 회전)` 한 줄:
   - `UComboAttackGA::PerformHit`(`Private/GAS/Ability/ComboAttackGA.cpp`): 대상마다 피해 GE를 적용한 직후 `Step.HitFeedback`(위치 = 대상 액터 위치, 회전 = 아바타 회전). 히트 스톱·줌을 거는 블록(약 328~335줄, "진영이 있는 적에게 하나라도 맞음" 조건)에서 `Step.ImpactFeedback`을 한 번(위치 = 그 조건을 만족한 첫 대상 위치, 회전 = 아바타 회전). 첫 대상 위치를 기억할 지역 변수를 더해도 된다.
   - `UHitReactComp`(`Private/Component/HitReactComp.cpp`): `OnHitReacted.Broadcast` 바로 앞에서 `ReactFeedback`(위치·회전 = 주인).
   - `ARuneEffectAct`(`Private/Rune/RuneEffectAct.cpp`): `OnRuneEffectStarted()` 호출 바로 앞에서 `StartFeedback`(액터 위치·회전), `OnRuneEffectApplied(Target)` 호출 바로 앞에서 `ApplyFeedback`(위치 = 대상, 회전 = 액터).
   - `UEnemyAttackGA`(`Private/GAS/Ability/EnemyAttackGA.cpp`): `EndWindup()`에서 한 번(같은 활성화에 두 번 불리지 않게 기존 상태 플래그를 확인) `AttackFeedback`(아바타 위치·회전), `ApplyHitToTarget`이 성공해 `OnAttackHit(Target)`을 부르기 직전에 `HitFeedback`(위치 = 대상).
   - `AEnemyChar::HandleDeath`(`Private/Enemy/EnemyChar.cpp`): Super 직후 `DeathFeedback`.
   - `UDodgeGA::ActivateAbility`(`Private/GAS/Ability/DodgeGA.cpp`): 회피 이동을 시작한 직후(커밋 성공 후) `DodgeFeedback`.
   - `ACrackedWallAct`(`Private/Level/CrackedWallAct.cpp`): `OnBroken()` 바로 앞에서 `BreakFeedback`.
3. 비어 있는 칸은 아무 일도 하지 않으므로 지금 에셋 동작은 바뀌지 않아야 한다(에셋은 Claude가 통합 때 넣는다).

## 수정 가능한 파일
- `RA/Source/RA/Private/Subsystem/FeedbackSubsys.cpp`
- `RA/Source/RA/Private/GAS/Ability/ComboAttackGA.cpp`
- `RA/Source/RA/Private/Component/HitReactComp.cpp`
- `RA/Source/RA/Private/Rune/RuneEffectAct.cpp`
- `RA/Source/RA/Private/GAS/Ability/EnemyAttackGA.cpp`
- `RA/Source/RA/Private/Enemy/EnemyChar.cpp` (`HandleDeath` 안 한 줄만. 체력 연출 코드는 건드리지 않는다)
- `RA/Source/RA/Private/GAS/Ability/DodgeGA.cpp`
- `RA/Source/RA/Private/Level/CrackedWallAct.cpp`

## 데이터
- 수치(셰이크 세기·거리, 이펙트 배율·오프셋, 볼륨·피치)는 모두 각 칸의 에디터 값이다. 코드에 상수를 두지 않는다. 값은 T038(Gemini)이 정하고 Claude가 에셋에 넣는다.

## 완료 기준
- [ ] `Build.bat -projectfiles` 후 `RAEditor Win64 Development` 빌드 성공 (두 단계 결과를 각각 보고)
- [ ] 수치·에셋 이름이 코드에 없다
- [ ] 칸이 비어 있으면 기존 동작이 바뀌지 않는다
- [ ] 동작 확인(사용자 확인 필요, Claude 통합 후 테스트 019): 망치 3타·플레이어 피격·보스 돌진·충격파에서 셰이크, 시스템 메뉴에서 셰이크를 끄면 흔들리지 않음, 타격·사망·회피·벽 파괴에 이펙트·소리

## 에디터에서 해야 할 일
- (Claude가 통합 때) `CS_Impact_Light`·`CS_Impact_Heavy`·`CS_Boss_Roar`(`UDefaultCameraShakeBase` 자식 BP), 엔진·Starter 기본 나이아가라·사운드로 임시 연결, 무기·플레이어·적·룬 효과 BP 칸 채우기, 테스트 019

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더: 테스트 없음: Claude가 통합 때 019를 만든다
- Architecture.md에 반영할 내용:
- 남은 문제:
