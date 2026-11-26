# T015 적 기반·AI·칸 정리·드롭 본문
- 마일스톤: M2-4
- 담당: Codex
- 브랜치: `feat-enemy-base-code` (구조 PR `feat-enemy-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 1장(이중 시드)·7.1.1, `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정, "임시 룬 3지선다" 결정, 아래 "구조"의 헤더 주석(동작 계약)
- 동시 진행 가능: T014, T016 (`GetLastDamageInstigator` 본문은 T014, 선언은 이미 있어서 따로 빌드된다)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Enemy/EnemyChar.h` / `Private/Enemy/EnemyChar.cpp` (생성자 기본값 구현됨)
- `RA/Source/RA/Public/AI/EnemyAIC.h` / `Private/AI/EnemyAIC.cpp`
- `RA/Source/RA/Public/AI/EnemyTargetBTS.h` / `Private/AI/EnemyTargetBTS.cpp` (생성자 키 필터 구현됨)
- `RA/Source/RA/Public/AI/EnemyAttackBTT.h` / `Private/AI/EnemyAttackBTT.cpp` (노드 메모리 구조체 `FEnemyAttackBTTMemory`는 .cpp 안)
- `RA/Source/RA/Public/AI/EnemyRepositionBTT.h` / `Private/AI/EnemyRepositionBTT.cpp` (노드 메모리 `FEnemyRepositionBTTMemory`)
- `RA/Source/RA/Public/Subsystem/EnemyEncounterSubsys.h` / `Private/Subsystem/EnemyEncounterSubsys.cpp`
- `RA/Source/RA/Public/Item/LootDropAct.h` / `Private/Item/LootDropAct.cpp`
- `RA/Source/RA/Public/Data/EnemyDropRow.h` (구조체만)
- 참고(고치지 않는다): `UDungeonDefinitionDA::CombatRewardChance`·`bCombatRewardRoomsOnly`, `URuneChoiceSubsys::RequestCombatRewardChoice`·`HasPendingChoice`·`OnRuneChoiceResolved`, `UDungeonSubsys::GetDefinition`·`GetRunSeed`·`GetCurrentFloor`·`WorldToCell`·`GetCell`, `RACombat::IsSameTeam`(T014)

## 할 일
1. **`AEnemyChar`** — 헤더 동작 계약(BeginPlay·CanAct·HandleDeath 1~6·EndPlay·SpawnDrops).
   - 태그 이벤트: `ASC->RegisterGameplayTagEvent(태그, EGameplayTagEventType::NewOrRemoved).AddUObject(...)`를 `ActionBlockedTags` 각각에.
   - 공격 취소: `FGameplayTagContainer{Ability.EnemyAttack}`로 `CancelAbilities(&Tags)`.
   - `HandleDeath` 처치 훅: Killer ASC가 있고 `!RACombat::IsSameTeam(KillerASC, 내 ASC)`이면 `SendGameplayEventToActor(Killer, Event.Rune.EnemyKill, Payload)`.
   - `SpawnDrops`: `DropTable->ForeachRow<FEnemyDropRow>`, `FMath::FRand() < Chance`, 개수 `FMath::RandRange`. 스폰 위치는 발밑(캡슐 반 높이만큼 내림) + 반경 안 무작위 수평 오프셋.
   - `EndPlay`: `IsDead()`가 아니면 `UnregisterEnemy`.
2. **`AEnemyAIC`** — 헤더 계약.
3. **`UEnemyTargetBTS`** — 헤더 계약 1~4. 시야 트레이스는 `ECC_Visibility`, 자신·목표 무시.
4. **`UEnemyAttackBTT`** — 헤더 계약. `ASC->OnAbilityEnded`(`FAbilityEndedData`)를 구독해 끝난 어빌리티의 `GetAssetTags()`에 `AbilityTag`가 있으면 `FinishLatentTask`.
5. **`UEnemyRepositionBTT`** — 헤더 계약.
6. **`UEnemyEncounterSubsys`** — 헤더 계약. 키는 `UDungeonSubsys`에 지형이 있을 때(`GetDefinition()` 있고 `WorldToCell` 성공) (현재 층, 칸). 보상 판정의 방 여부는 `GetCell`의 `bIsRoom`. `OnRuneChoiceResolved`는 처음 대기할 때 `AddDynamic`으로 한 번 구독한다.
7. **`ALootDropAct`** — 생성자 충돌·기본 메시(`/Engine/BasicShapes/Sphere`, 작은 크기)·색(동적 머티리얼 또는 `SetVectorParameterValueOnMaterials`), `BeginPlay` 튀어 오름(선택).

## 수정 가능한 파일
- `RA/Source/RA/Private/Enemy/EnemyChar.cpp`
- `RA/Source/RA/Private/AI/EnemyAIC.cpp`
- `RA/Source/RA/Private/AI/EnemyTargetBTS.cpp`
- `RA/Source/RA/Private/AI/EnemyAttackBTT.cpp`
- `RA/Source/RA/Private/AI/EnemyRepositionBTT.cpp`
- `RA/Source/RA/Private/Subsystem/EnemyEncounterSubsys.cpp`
- `RA/Source/RA/Private/Item/LootDropAct.cpp`

## 데이터
- 없음. 적 수치·BT·드롭 테이블은 T018(Gemini).

## 완료 기준
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [x] 적이 죽으면 마지막 공격자에게 `Event.Rune.EnemyKill`이 한 번만 간다(룬 효과 액터로 죽여도) (T015 호출 경로 코드 검토, 마지막 공격자·팀 판정은 T014 통합 후 T018에서 사용자 확인)
- [x] 층 이동으로 사라진 적은 칸 정리·보상을 일으키지 않는다 (코드 검토)
- [x] 같은 칸은 출정마다 보상 판정을 한 번만 한다. 3지선다가 열려 있을 때 정리하면 닫힌 뒤 열린다 (코드 검토)
- [ ] 경직·기절·넉백이 붙으면 진행 중인 적 공격이 취소되고 이동이 멈춘다 (사용자 확인 필요, T018)

## 에디터에서 해야 할 일
- 없음. BT·블랙보드·적 BP·테스트 폴더는 T017·T018(Gemini).

## 완료 보고 (수행자가 작성)
- 변경한 파일: `Private/Enemy/EnemyChar.cpp`, `Private/AI/EnemyAIC.cpp`, `Private/AI/EnemyTargetBTS.cpp`, `Private/AI/EnemyAttackBTT.cpp`, `Private/AI/EnemyRepositionBTT.cpp`, `Private/Subsystem/EnemyEncounterSubsys.cpp`, `Private/Item/LootDropAct.cpp`, 이 요청서.
- 동작 설명
  1. 시작 조건은 적의 `BeginPlay`와 AI 빙의다. 적은 등장한 층·칸에 등록되고 `AEnemyAIC`가 적 BP의 BT를 실행한다.
  2. `UEnemyTargetBTS`가 플레이어 감지·이탈 거리와 최초 감지 시야를 검사하고 블랙보드와 회전 목표를 갱신한다. `UEnemyRepositionBTT`는 목표 기준 위치를 내비메시에 투영해 표준 `MoveTo`에 넘긴다.
  3. `UEnemyAttackBTT`는 태그로 공격을 활성화하고 종료까지 기다린다. 활성화 중 즉시 종료된 결과도 처리한다. 행동 차단 태그가 붙으면 `AEnemyChar`가 공격과 AI 이동을 중단하고 BT의 `CanAct`가 행동 가지를 제어한다.
  4. 체력 0이면 어빌리티·AI·이동을 정지하고 캡슐이 플레이어를 통과시키게 한다. 사망 연출 뒤 마지막 공격자의 진영을 검사해 `Event.Rune.EnemyKill`을 보내고, 드롭 행 판정에 성공하면 발밑에 아이템 ID와 수량을 가진 구체를 떨어뜨린다.
  5. 그 층·칸의 마지막 적이 죽으면 `OnEncounterCleared`를 보내고 `RunSeed` 난수로 출정당 한 번 보상을 판정한다. 이미 선택 화면이 열려 있으면 그 선택이 해결된 다음 틱에 대기 보상을 연다. 층 전환으로 사라지는 적은 등록에서 빠진다.
  6. 조정 위치는 적 BP의 `BehaviorTree`·`DetectRadius`·`LoseTargetRadius`·`AttackRange`·`bRequireLineOfSight`·`ActionBlockedTags`·`DeathLifeSpan`·`DropTable`·`DropActorClass`·`DropScatterRadius`, BT 태스크의 `AbilityTag`와 위치 조정 값, 던전 DA의 `CombatRewardChance`·`bCombatRewardRoomsOnly`, 드롭 행의 `Chance`·`MinCount`·`MaxCount`, 드롭 BP의 `PickupRadius`·`DropColor`다.
- 검증
  - Visual Studio 프로젝트 파일 재생성 성공. UE 5.8.4 엔진에 포함된 .NET 10과 UnrealBuildTool의 공식 `-ProjectFiles` 기능으로 `RA.sln`·`RA.slnx`를 생성했다.
  - `RAEditor / Win64 / Development` 빌드 성공. 변경한 C++ 7개 파일의 독립 컴파일과 `UnrealEditor-RA.dll` 링크를 확인했다.
  - `git diff --check` 통과. 마지막 공격자와 팀 판정은 T014, 공격 어빌리티 본문은 T016에서 제공한다.
- 테스트 폴더: 테스트 없음. 에셋·테스트 폴더는 T017·T018에서 만든다.
  - T018의 `Content/RA/Test/012_MineEnemies/`에서 적을 접근시킨 뒤 공격 도중 경직·기절·넉백을 적용한다. 공격과 AI 이동이 멈추고 차단 태그가 모두 해제되면 BT가 행동을 재개하는지 확인한다.
  - 직접 공격과 룬 효과로 적을 각각 마무리해 공격자에게 처치 훅이 한 번씩 도착하고, 드롭 확률을 1로 설정한 행의 구체가 표시되는지 확인한다. `RuneSet Vampire` 상태에서는 체력 회복으로 처치 훅을 확인할 수 있다.
  - 보상 확률을 1로 설정한 테스트 던전에서 마지막 적을 처치해 선택이 열리는지 확인한다. 선택이 진행 중일 때 다른 칸도 정리하면 기존 선택을 확정한 뒤 대기 보상이 열려야 한다. 층을 이동했다 돌아와 같은 칸을 다시 정리하면 추가 보상은 없어야 한다.
- Architecture.md에 반영할 내용: 알려진 제한의 T015 빈 함수 표기를 갱신한다. 전투 보상 대기는 `OnRuneChoiceResolved` 브로드캐스트가 끝난 다음 틱에 처리한다. README 1장은 부산물을 `RunSeed` 생성 대상으로 설명하지만 T015 요청서와 적 기반 아키텍처는 드롭에 `FMath` 난수를 지정한다. T015는 요청서의 드롭 계약을 적용했다.
- 남은 문제: T014·T016 통합 및 T017·T018 에셋 연결 후 사용자 PIE 확인이 필요하다. 부산물 획득은 M2-5에서 연결한다. 선택 사항인 드롭 튀어 오름 연출은 생략했다.
