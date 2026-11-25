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
- [ ] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [ ] 수치·룬 이름이 코드에 하드코딩되지 않음
- [ ] 연쇄 제한(`MaxInstancesPerSource`, `MaxChainDepth`, `AffectedActors`, `MaxTargets`)이 계약대로 걸린다 (코드 검토)
- [ ] 동작은 T012 테스트(`Content/RA/Test/009_RuneEffects`)에서 사용자 확인

## 에디터에서 해야 할 일
- 없음. 효과 액터 BP(`BP_Rune_*`)와 테스트 폴더는 T012(Gemini)가 만든다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 에셋이 없어 T012에서 확인한다.
- Architecture.md에 반영할 내용:
- 남은 문제:
