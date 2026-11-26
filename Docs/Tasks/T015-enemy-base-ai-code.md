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
- [ ] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [ ] 선언·시그니처를 바꾸지 않았다. 수치·적 이름이 코드에 하드코딩되지 않았다
- [ ] 적이 죽으면 마지막 공격자에게 `Event.Rune.EnemyKill`이 한 번만 간다(룬 효과 액터로 죽여도) (코드 검토, 동작은 T018 테스트에서 사용자 확인)
- [ ] 층 이동으로 사라진 적은 칸 정리·보상을 일으키지 않는다 (코드 검토)
- [ ] 같은 칸은 출정마다 보상 판정을 한 번만 한다. 3지선다가 열려 있을 때 정리하면 닫힌 뒤 열린다 (코드 검토)
- [ ] 경직·기절·넉백이 붙으면 진행 중인 적 공격이 취소되고 이동이 멈춘다 (사용자 확인 필요, T018)

## 에디터에서 해야 할 일
- 없음. BT·블랙보드·적 BP·테스트 폴더는 T017·T018(Gemini).

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 에셋·테스트 폴더는 T017·T018
- Architecture.md에 반영할 내용:
- 남은 문제:
