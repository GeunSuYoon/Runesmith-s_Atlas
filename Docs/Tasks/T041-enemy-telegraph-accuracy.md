# T041 적 공격 경로 표시와 실제 공격 맞추기
- 마일스톤: M3-4
- 담당: Claude(외부)
- 브랜치: `fix-enemy-telegraph` (`feat-m3-4-final`에서 갈라 낸다. 그 브랜치를 `main`처럼 기준으로 삼는다)
- 먼저 읽을 것: `AGENTS.md`, `README.md` 7.1.1, `Docs/Rules/Architecture.md`의 "적 기반·피격 반응·AI" 결정 표(적 공격·공격 경로 표시 줄)와 "알려진 제한" 첫 항목, `Docs/M3-4.md` 3장

**AGENTS.md와 이 요청서만 따른다. 허브·통합 역할(새 세션 시작, 다른 요청서 작성, PR·머지)은 하지 않는다.** 설계 수준 수정(기반 클래스의 선언·private 멤버·`UPROPERTY` 추가)은 이 요청서 범위 안에서 해도 된다. 대신 바꾼 선언을 완료 보고의 "Architecture.md에 반영할 내용"에 적는다(`Architecture.md`는 Claude가 통합 때 고친다).

## 구조 (이미 있는 파일)
- `RA/Source/RA/Public/GAS/Ability/EnemyAttackGA.h` · `Private/GAS/Ability/EnemyAttackGA.cpp` — 적 공격 기반. 뒷걸음, `LockAimAndShowTelegraph`, `GetTelegraphShape`, `GetLockedAttackLength`, `EndWindup`, `ApplyEnemyData`, 진단 로그 `[EnemyAI]`
- `EnemyChargeGA`(돌진, `RootMotionSource_ConstantForce`) · `EnemyMeleeGA`(구 스윕) · `EnemyProjectileGA`(투사체) · `EnemyHazardGA`(장판, 이미 `LockedCastDistance`로 맞춰 둠 — 참고용)
- `RA/Source/RA/Public/Subsystem/EnemyTelegraphSubsys.h` · `Public/Enemy/EnemyTelegraphAct.h` — 표시 스폰·모양
- `RA/Source/RA/Public/AI/EnemyTargetBTS.h` — 목표 바라보기(`SetFocus`/`ClearFocus`)

## 할 일

증상(2026-11-26 사용자 확인): 적이 공격 직전에 바닥에 보여 주는 경로 표시와 실제로 공격이 지나가는 곳이 완전히 맞지 않는다. 표시가 나온 뒤에는 **표시된 범위 그대로** 공격이 나가야 한다.

1. 원인을 코드로 확인한다. 의심 지점(가설, 확인 전):
    - **돌진 거리:** `ConstantForce` 루트 모션은 마찰·가속·끝 속도 처리 때문에 `속도 × 시간`과 실제 이동 거리가 다를 수 있다. 시간이 아니라 **시작 위치에서 잠근 길이만큼 갔는지**로 돌진을 끝내야 한다.
    - **시작점·방향:** 표시는 잠근 순간 적 발밑에 놓이는데, 잠근 뒤 남은 준비 시간 동안 적이 회전하거나 미끄러지면(뒷걸음 루트 모션의 끝 속도, 피격 밀림, BT의 `SetFocus`) 실제 시작점·방향이 달라진다. 잠근 순간의 위치·방향을 저장하고, 판정은 그 값을 쓰거나 남은 준비 동안 이동·회전을 막는다.
    - **근접:** 스윕 판정 위치·방향이 `GetTelegraphShape`가 그린 것과 같은지(판정 시점의 적 위치/회전을 쓰는지).
    - **투사체:** 발사 위치(높이·오프셋)와 방향이 표시와 같은지.
    - **표시 모양:** `AEnemyTelegraphAct::SetShape`의 시작·길이·폭 해석(평면 메시의 원점·축척)이 GA가 넘긴 값과 같은지.
2. 확인한 원인을 고친다. 고칠 곳은 위 기반 클래스들이다. 적 이름·특정 BP를 코드에서 참조하지 않는다. 새 수치가 필요하면 `UPROPERTY(EditDefaultsOnly)`로 노출하고 C++ 생성자 값은 초깃값으로만 쓴다(AGENTS.md 3장).
3. 기존 진단 로그(`aim locked`·`charge end`·`charge interrupted`)는 남기고, 고친 뒤 표시 길이와 실제 거리를 비교할 수 있게 근접·투사체에도 같은 형식의 로그를 필요한 만큼 더한다.
4. **수치(준비 시간·`PreAttackDelay`·거리 등)는 바꾸지 않는다.** 벌레·박쥐·거미는 표시가 0.2~0.25초만 보인다. 표시 시간을 늘려야 한다고 판단되면 고치지 말고 완료 보고의 "남은 문제"에 제안으로 적는다(밸런스 결정은 사용자가 한다).
5. 보스 GA(`GA_Enemy_GiantSpider_*`, `bApplyEnemyDataAttack` = false)와 소환·장판 GA가 깨지지 않게 한다.

## 수정 가능한 파일
- `RA/Source/RA/Public/GAS/Ability/EnemyAttackGA.h` · `RA/Source/RA/Private/GAS/Ability/EnemyAttackGA.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyChargeGA.h` · `RA/Source/RA/Private/GAS/Ability/EnemyChargeGA.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyMeleeGA.h` · `RA/Source/RA/Private/GAS/Ability/EnemyMeleeGA.cpp`
- `RA/Source/RA/Public/GAS/Ability/EnemyProjectileGA.h` · `RA/Source/RA/Private/GAS/Ability/EnemyProjectileGA.cpp`
- `RA/Source/RA/Public/Enemy/EnemyTelegraphAct.h` · `RA/Source/RA/Private/Enemy/EnemyTelegraphAct.cpp`
- `RA/Source/RA/Public/Subsystem/EnemyTelegraphSubsys.h` · `RA/Source/RA/Private/Subsystem/EnemyTelegraphSubsys.cpp`
- `RA/Source/RA/Public/AI/EnemyTargetBTS.h` · `RA/Source/RA/Private/AI/EnemyTargetBTS.cpp`
- 이 요청서의 "완료 보고" 칸

이 밖의 파일(특히 `Docs/`의 다른 문서, `Docs/Milestones.md`, `Docs/Rules/Architecture.md`, CSV, `.uasset`)은 고치지 않는다. 다른 파일을 고쳐야 하면 고치지 말고 보고한다. 같은 기간 Claude(허브 쪽)는 `Docs/`와 패키지 설정만 다루므로 위 파일과 겹치지 않는다.

## 데이터
- `DT_Dungeon_OldMine_EnemyData` ← `RA/Content/RA/Data/01_OldMine/EnemyData.csv`(읽기만). 공격 수치는 이 행이 GA 활성화마다 덮어쓴다.

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공: `"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" -projectfiles "-project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -game -engine` (UnrealBuildTool.exe를 직접 부르면 .NET 오류가 난다)
- [ ] `RAEditor Win64 Development` 빌드 성공: `"...\Build.bat" RAEditor Win64 Development "-Project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -WaitMutex` (에디터가 열려 있으면 "RA - " 창만 `/F` 없이 닫고 빌드한다)
- [ ] 완료 보고에 재생성 결과와 빌드 결과를 **각각** 적었다
- [ ] 수치가 하드코딩되지 않았다. 새 값은 `EditDefaultsOnly`
- [ ] 코드에 적 이름·BP 이름이 없다
- [ ] 돌진: 잠근 표시 길이와 실제로 달린 거리가 벽·명중으로 멈춘 경우를 빼고 같다(로그로 비교할 수 있다)
- [ ] 근접·투사체: 판정 위치·방향이 표시와 같다
- [ ] 동작 확인은 **사용자 확인 필요**로 남긴다. 에이전트는 PIE를 실행하지 않는다(AGENTS.md 7장)
- [ ] `feat-m3-4-final` 위에 커밋했다. 커밋 메시지는 `fix: <한국어 요약>`. 푸시·PR은 하지 않는다(사용자가 요청하면 그때)

## 에디터에서 해야 할 일
- 이 작업은 C++만 고친다. 에디터 에셋은 만들지 않는다.
- 확인용 테스트 레벨은 기존 `Content/RA/Test/012_MineEnemies/Lvl_Test_MineEnemies`(광산 적 5종 방)를 재사용한다. 설정을 바꿔야 확인할 수 있으면 필요한 구성을 여기 적어 두면 Claude가 통합하면서 `Content/RA/Test/025_TelegraphAccuracy/`로 만든다.
- 사용자 확인 절차: `Lvl_Test_MineEnemies` PIE → 방마다 적이 공격하게 한 뒤 출력 로그 `[EnemyAI]`의 `aim locked`(표시 길이)와 `charge end`(달린 거리·멈춘 이유)를 비교하고, 화면에서 공격이 표시 범위를 벗어나지 않는지 본다. 보스는 `Lvl_Test_BossQuest` → 출정 → `RA.GoFloor 2`로 확인한다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 원인:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 빌드: 프로젝트 파일 재생성 결과 / RAEditor 빌드 결과
- 테스트 폴더: (재사용한 테스트와 확인 방법·기대 결과, 또는 Claude에게 만들어 달라는 구성)
- Architecture.md에 반영할 내용:
- 남은 문제:
