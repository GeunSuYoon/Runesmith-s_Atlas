# T010 룬 효과 액터 본문: 기반·충격파·장판·넉백·연쇄
- 마일스톤: M2-1
- 담당: Codex
- 브랜치: `feat-rune-effect-actors` (구조 PR `feat-rune-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 5장·8.1 "룬 후속 효과", `Docs/Rules/Architecture.md`의 "룬 후속 효과" 결정과 6종 매핑 표, 아래 "구조"의 헤더 주석(동작 계약)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Rune/RuneEffectAct.h` + `Private/Rune/RuneEffectAct.cpp` (`FRuneEffectContext`, `SpawnRuneEffect`, 공통 헬퍼)
- `RA/Source/RA/Public/Rune/RuneBurstAct.h` + `.cpp`
- `RA/Source/RA/Public/Rune/RuneFieldAct.h` + `.cpp`
- `RA/Source/RA/Public/Rune/RuneKnockbackAct.h` + `.cpp`
- `RA/Source/RA/Public/Rune/RuneChainAct.h` + `.cpp`

선언과 시그니처는 바꾸지 않는다. 바꿔야 하면 먼저 보고한다(AGENTS.md 4장). 이 액터들은 룬 훅(`Event.Rune.*`)을 보내지 않는다.

## 할 일
각 헤더 주석의 "동작 계약"이 기준이다.

1. **`ARuneEffectAct`**
    - 생성자: 루트 `USceneComponent` 하나(파생 BP가 나이아가라·메시를 붙인다).
    - `SpawnRuneEffect`: `World->SpawnActorDeferred<ARuneEffectAct>(클래스, Transform, Owner = SourceASC 아바타, Instigator = 아바타 Pawn, AlwaysSpawn)` → `InitializeRuneEffect` → `FinishSpawning`. 그 전에 같은 SourceASC·같은 클래스의 살아 있는 액터를 세어 `MaxInstancesPerSource`(클래스 기본값, 레벨 = Context.Stack, 0 = 제한 없음) 이상이면 가장 먼저 만든 것부터 `Destroy`. (살아 있는 목록은 `TActorIterator` 또는 클래스별 static 약한 참조 목록 중 단순한 쪽)
    - `GetValueAtStack`: `Value.GetValueAtLevel(RuneContext.Stack, &컨텍스트 문자열)`.
    - `BeginPlay`: `EffectLifeSpan` > 0이면 `SetLifeSpan`, `OnRuneEffectStarted`.
    - `IsValidEffectTarget`, `ApplyEffectToTarget`: 헤더 계약대로. 스펙 레벨 = Stack, 컨텍스트 소스 오브젝트 = Rune, Instigator = 주인 아바타. 성공하면 `OnRuneEffectApplied`.
2. **`ARuneBurstAct`**: `BeginPlay`에서 `Burst`. 겹침 검사는 `OverlapMultiByObjectType`(Pawn·WorldDynamic, 구 반경). 부채꼴은 수평 각도로 거른다. 가까운 순서로 `MaxTargets`까지.
3. **`ARuneFieldAct`**: `BeginPlay`에서 반경 결정 → `OnFieldSized` → 즉시 한 번 + `PulseInterval` 반복 타이머 → `EndPlay`에서 타이머 해제.
4. **`ARuneKnockbackAct`**: Tick sweep 이동, `HandleBlocked`·`FinishKnockback`. 연쇄는 `SpawnRuneEffect(같은 클래스, 부딪힌 대상 위치·같은 방향, Context 복사 + ChainDepth + 1 + AffectedActors 추가 + TargetActor = 부딪힌 대상)`. 벽 피해는 `ExtraSetByCaller`로 `SetByCaller.DamageMultiplier`를 (Context 값 또는 1) × `WallHitDamageMultiplier`로 넘긴다. 대상이 죽거나 사라지면 바로 끝낸다.
5. **`ARuneChainAct`**: `BeginPlay`에서 `TargetLimit = GetValueAtStack(MaxTargets)` → `ChainNext`를 `LinkInterval` 간격 타이머로 반복(0이면 반복문) → 다 하면 `DestroyDelay` 뒤 제거.

## 수정 가능한 파일
- `RA/Source/RA/Private/Rune/RuneEffectAct.cpp`
- `RA/Source/RA/Private/Rune/RuneBurstAct.cpp`
- `RA/Source/RA/Private/Rune/RuneFieldAct.cpp`
- `RA/Source/RA/Private/Rune/RuneKnockbackAct.cpp`
- `RA/Source/RA/Private/Rune/RuneChainAct.cpp`
- 이 요청서의 "완료 보고" 칸

## 데이터
- 반경·거리·시간·개수는 모두 각 클래스의 `FScalableFloat` 블루프린트 기본값(T012가 `CT_Rune_Stack` 행으로 채운다)에서 읽는다. 코드에 수치·룬 이름을 적지 않는다. (생성자의 `DestroyDelay` 같은 초깃값은 헤더에 이미 있다)

## 완료 기준
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 수치·룬 이름이 코드에 하드코딩되지 않음
- [x] 연쇄 제한(`MaxInstancesPerSource`, `MaxChainDepth`, `AffectedActors`, `MaxTargets`)이 계약대로 걸린다 (코드 검토)
- [ ] 동작은 T012 테스트(`Content/RA/Test/009_RuneEffects`)에서 사용자 확인 필요

## 에디터에서 해야 할 일
- 없음. 효과 액터 BP(`BP_Rune_*`)와 테스트 폴더는 T012(Gemini)가 만든다.

## 완료 보고 (수행자가 작성)

- 변경 파일은 `RA/Source/RA/Private/Rune/`의 `RuneEffectAct.cpp`, `RuneBurstAct.cpp`, `RuneFieldAct.cpp`, `RuneKnockbackAct.cpp`, `RuneChainAct.cpp`와 이 요청서다.
- Visual Studio 프로젝트 파일 재생성은 UE 5.8.4의 `Build.bat -projectfiles`로 성공했다.
- `RAEditor Win64 Development`는 UE 5.8.4의 UnrealBuildTool로 빌드에 성공했다. 프로젝트 파일 생성에는 VS 2022의 .NET 10 C# 프로젝트 지원 경고가 있었고, 두 단계 모두 `NarshaMCP` 의존성 선언 경고가 있었다.

### 동작 설명

1. 룬 훅 또는 후속 GA가 `SpawnRuneEffect`를 호출하면, 같은 주인 ASC와 같은 클래스의 효과가 동시 개수 한도에 찼을 때 가장 먼저 생성한 효과부터 제거한다. 새 효과는 중첩과 SetByCaller를 받은 뒤 시작한다.
2. 충격파는 범위 안의 적합한 대상을 가까운 순서로 골라 한 번 적용한다. 장판은 생성 즉시 적용하고, 만료될 때까지 주기마다 액터당 한 번씩 적용한다.
3. 넉백은 대상에 `Status.Knockback`을 붙이고 캐릭터 캡슐을 수평으로 밀어낸다. 벽 충돌은 배율을 반영하며, 적 충돌은 깊이와 방문 기록 조건을 만족할 때 두 대상에 GE를 적용하고 넉백을 잇는다. 넉백이 끝나면 태그를 제거한다.
4. 연쇄는 시작 대상 또는 직전에 연결한 대상을 기준으로 다음 대상을 고른다. 시작 대상과 이미 연결한 대상을 제외하고, 대상 수 한도 또는 후보 소진에 도달하면 종료한다.
5. 공통 기반은 주인과 사망 대상을 제외하고 대상 ASC의 태그 조건을 확인한다. GE는 룬 중첩 레벨로 적용하며, 성공하면 BP 연출 이벤트를 호출한다.

조정은 T012가 구성할 `/Game/RA/Rune/` 아래 `BP_Rune_*` 클래스 기본값에서 한다. `Radius`, `Distance`, `Duration`, `EffectLifeSpan`, `MaxInstancesPerSource`, `MaxChainDepth`, `MaxTargets`, `WallHitDamageMultiplier`는 `CT_Rune_Stack` 행으로 연결한다. `ConeHalfAngle`, `PulseInterval`, `LinkInterval`, `DestroyDelay`와 `TargetTagRequirements`는 BP 클래스 기본값에서 조정한다.

### 테스트

이 작업의 테스트 에셋은 T012의 `Content/RA/Test/009_RuneEffects`에서 마련한다. T012가 테스트 레벨·GameMode·플레이어·허수아비를 생성하고 `PC_Player`를 재사용한다. 사용자가 `Lvl_Test_RuneEffects`에서 장착 중첩을 바꿔 가며 아래 동작을 확인한다.

- 파쇄 3중첩으로 다수의 허수아비를 앞뒤에 두고 3타를 적중시킨다. 전방 부채꼴 안의 허수아비만 충격파 피해를 받는다.
- 불꽃 장판 범위 안팎에 허수아비를 두고 타격한다. 범위 안에서는 생성 직후와 이후 주기에 화상 GE가 적용되고, 2중첩에서는 범위와 지속시간이 늘어난다.
- 돌풍으로 허수아비를 다른 허수아비 또는 벽 방향으로 민다. 중첩별 연쇄 한도와 벽 피해 배율이 적용되고, 이동이 끝나면 `Status.Knockback`이 사라진다.
- 벼락 3중첩으로 주변에 허수아비가 있는 적에게 3타를 맞힌다. 가까운 주변 대상부터 설정된 수까지 연쇄가 이어지고 같은 대상에는 되돌아가지 않는다.

### 통합 시 확인

`Architecture.md`의 룬 효과 액터 본문 상태를 구현 완료로 갱신할 수 있다. T012의 에셋 연결과 사용자 PIE 확인이 남아 있다. 처치 훅과 적 AI의 상태 태그 반응은 M2-4에서 연결한다.
