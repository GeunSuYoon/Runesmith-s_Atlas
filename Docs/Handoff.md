# 인수인계 — Claude 대화 이어가기

- 작성: 2026-11-26 (Claude, 세션 "로컬 Claude 대화 포멧 호환성")
- 목적: 이 PC의 Claude 세션들에서 나눈 대화(결정, 작업 방식, 진행 상황)를 다른 PC나 다른 Claude 세션에서 그대로 이어가기 위한 문서다.
- 근거: Claude 메모리 14개(`%USERPROFILE%\.claude\projects\C--GeunSu-RA-Runesmith-s-Atlas\memory\`), git 기록, 통합 허브 세션의 마지막 대화.
- 이 문서는 **작성 시점의 스냅샷**이다. 쓰기 전에 `git log`, `gh pr list`, `Docs/Milestones.md`로 최신 상태를 확인한다.

---

## 0. 새 세션에서 쓰는 법

저장소 루트(`Runesmith-s_Atlas`)에서 Claude를 열고 아래 문장을 붙여 넣는다.

```
Docs/Handoff.md를 읽고, 거기 적힌 작업 방식과 사용자 규칙을 이 대화에서 그대로 따라 줘.
그다음 git log·gh pr list·Docs/Milestones.md로 문서 이후 바뀐 점을 확인하고, 지금 할 일을 알려 줘.
```

- `CLAUDE.md`·`AGENTS.md`·`Docs/Rules/*`는 git에 있어 자동으로 읽힌다. 이 문서는 **git에 없는 것**(메모리에만 있던 사용자 규칙과 대화 맥락)을 채운다.
- 메모리를 통째로 옮기고 싶으면 위 memory 폴더를 새 위치의 `%USERPROFILE%\.claude\projects\<새 경로 이름>\memory\`에 복사한다. 이 문서만으로도 이어갈 수 있게 내용을 모두 아래에 적었다.

---

## 1. 프로젝트 요약

- **Runesmith's Atlas (RA)**: 쿼터뷰 싱글 플레이 로그라이트 탐사 액션 RPG. UE 5.8(이 PC는 5.8.4, `C:\Program Files\Epic Games\UE_5.8`), Windows.
- **1인 개인 프로젝트**(팀 아님). 일정 2026-11-23 ~ 2026-12-13, **콘텐츠 동결 2026-12-10**은 옮기지 않는다.
- 기획 출처: "3주 게임 프로젝트 아이디어" 대화에서 "룬 대장간"(룬으로 개조하는 망치 액션)과 "미궁의 지도상"(탐사한 지도를 파는 귀환 판단 게임)을 합쳤다. 기획서는 `README.md`.
- 저장소: GitHub `GeunSuYoon/Runesmith-s_Atlas`, 로컬 `C:\GeunSu\RA\Runesmith-s_Atlas`, 언리얼 프로젝트는 `RA/RA.uproject`.
- 이전 팀 프로젝트(ProjectSR, EclipseTheNinja, Unreal10thGAS — `C:\GeunSu\UnrealProject`)는 명명 규칙 참고용이다.
- 일정상 설정 비용과 범위 축소를 무겁게 본다.

---

## 2. 작업 방식 (사용자와 정한 것)

### 2.1 세 에이전트와 허브 세션
- 사용자가 Claude·Codex·Gemini 세 에이전트를 혼자 조율한다. 역할은 `AGENTS.md` 4장·`CLAUDE.md`에 있다.
- **통합 허브 세션**(Claude): 다른 대화·에이전트가 끝낸 작업을 저장소에 합치는 곳이다. 이 PC에서는 세션 "통합 작업 계획"이다.
- 허브의 흐름: 다른 에이전트 결과를 받는다 → 그 요청서(`Docs/Tasks/T0xx`)와 브랜치·diff를 대조해 검토한다(명명, 수정 범위, 하드코딩된 콘텐츠 이름, BP 부모 클래스는 에디터 MCP로 확인) → `Architecture.md` 갱신 → 다음 `[요청 알림]` 블록을 사용자에게 준다.
- **Codex는 단순 코드 작업만**(토큰 소모가 크다). Claude가 먼저 구조(헤더·선언·시그니처·빈 `.cpp`, 빌드 통과)를 `main`에 올리고 요청서를 쓴다. Codex는 본문만 채운다.
- Codex는 `%TEMP%\RA-T0xx` 워크트리에서 일하고, 커밋하지 않은 채 끝낼 때가 있다.
- 2026-11-25 시험 운영: Claude 토큰 사용이 다른 에이전트보다 훨씬 많아서, Claude = 설계·구조·요청서·최종 검토·머지, Codex = 코드 본문 + 빌드 확인, Gemini = 에디터 MCP 에셋·테스트 폴더·데이터 가져오기·문서 관리·PR 1차 검토로 나눠 보는 중이다. 규칙 문서는 아직 이 시험에 맞춰 고치지 않았다.
- 계획만 있고 하지 않은 것: `CLAUDE.md`가 `GenerateRules.md`·`Architecture.md`를 자동으로 불러오지 않게 하기(세션마다 약 46KB), `Architecture.md` 줄이기.

### 2.2 git
- 사용자가 요청하면 Claude가 git을 끝까지 맡는다: 커밋 → 푸시 → `gh`로 PR → "머지해 줘"에 머지. `gh`는 인증되어 있다. **머지는 매번 따로 요청을 받는다.**
- 커밋 메시지는 `<타입>: <한국어 요약>`이다. 끝에 Claude 공동 작성자 줄을 붙인다.
- **머지를 묻기 전에 에디터를 닫는다**: `taskkill /IM UnrealEditor.exe`(`/F` 없이) → 프로세스가 사라졌는지 확인한다. 저장 창 등으로 안 닫히면 사용자에게 알리고, 강제 종료하지 않는다. 연결된 세션이 에디터를 쓰는 중이면 닫지 않는다. (PR #14·#16에서 에디터 파일 잠금 때문에 머지 후 checkout이 반쯤 실패했다.)
- 머지 뒤 지금 checkout된 브랜치에서 main으로 옮길 때: `git checkout main`을 먼저 하지 말고 `git fetch origin main:main` → `git checkout main` 순서로 한다(파일이 같아 디스크가 바뀌지 않는다). 이미 반쯤 실패했으면 남은 파일이 origin/main과 해시가 같은지 확인 → `git stash push -u -- RA/Content/RA` → pull → 확인 → stash drop.
- **한 checkout을 여러 작성자가 함께 쓴다.** 2026-11-24에 Codex가 작업 중 브랜치를 바꿔 Claude의 문서 커밋(PR #13)이 Codex 초안 위에 올라가 main에 섞였다. 커밋 전에 `git log --graph`와 현재 브랜치를 확인하고, 이 폴더에서 두 작성자가 동시에 쓰지 않게 한다.
- `RA/.claude/settings.local.json`은 로컬 전용(추적 안 함)이다. 커밋하지 않는다.

### 2.3 마무리 단계는 새 세션에서
- 마무리 단계(위임 작업 완료, 에셋 연결, 테스트, PR 열기)는 **허브가 아닌 새 세션**에서 한다(사용자 결정, 2026-11-24, 고정된 방식). 허브 문맥을 작게 유지하고 단계별로 검토하기 위해서다.
- 허브에서 `start_session`(user_asked, fresh 브리프, **같은 폴더** — 에디터와 MCP가 이 checkout에 묶여 있다)으로 연다. 허브는 결과를 검토하고 요청이 있으면 머지한다.
- 브리프에 꼭 넣을 것: "사용자에게는 한국어로 답한다", "PIE는 하지 않고 확인 절차와 기대 결과를 사용자에게 준다".

---

## 3. 사용자 규칙 (메모리에만 있던 것)

| 규칙 | 내용 |
| :--- | :--- |
| 한국어 | 모든 답변·요약 상자·질문을 한국어로 쓴다. 새로 만드는 세션도 같다. 코드 식별자·명령어는 그대로 둔다. |
| 플레이 테스트는 사용자가 | 에이전트는 PIE를 실행하지 않는다(자동 입력 포함). 빌드·BP 컴파일·MCP 조회까지만 하고, 조작 순서와 기대 결과를 사용자에게 준다. 완료 기준의 PIE 항목은 "사용자 확인 필요"로 남긴다. |
| 필수 테스트 알림 | 머지나 다음 작업으로 넘어가기 전에, 테스트가 꼭 필요하면 따로 한 줄로 쓴다: "머지 전 필수 테스트: (무엇·어디서·기대 결과·왜 막는지)" 또는 필수 테스트가 없다고 쓴다. 다음 작업이 기대는 기반이 깨질 수 있는 테스트만 해당한다. (사용자가 테스트 없이 머지를 요청할 때가 있다, 예: PR #28.) |
| 에디터 끄고 켜기 | 빌드 전후 에디터를 묻지 않고 닫고 다시 열어도 된다("빌드 전후로 너가 알아서 에디터 끄고 켜"). 정상 종료만 한다. 단, `AGENTS.md`의 에디터 종료 규칙에 따라 일이 끝나면 직접 켠 에디터는 닫는다. 사용자가 열어 두라고 하면 그대로 둔다. |
| 최적화는 나중에 | 개발 중 최적화는 대부분 건너뛴다. 사용자가 나중에 한꺼번에 고치고 트러블슈팅 문서로 쓴다. 성능만의 문제로 검토·머지를 막지 않고 짧게 언급만 한다. 정확성 버그는 고친다. **이 방침을 저장소 규칙 문서(`AGENTS.md`·요청서·`Architecture.md`)에 적지 않는다**(사용자 요청). |

---

## 4. 환경과 도구 주의 사항

### 4.1 빌드
`AGENTS.md` 6장 절차(프로젝트 파일 재생성 → `RAEditor Win64 Development` 빌드)를 따른다. 이 PC에서는 `UnrealBuildTool.exe`를 직접 부르면 ".NET 설치 필요" 오류가 난다. 아래 명령은 동작한다.

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" -projectfiles "-project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -game -engine
```

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" RAEditor Win64 Development "-Project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -WaitMutex
```

- 새 UCLASS를 더하면 에디터를 닫고 빌드한다(Live Coding이 새 클래스에 불안정하다).
- 패키지 빌드는 `RunUAT BuildCookRun -iostore`로 약 4분 걸렸다(M1-5). 결과는 `RA/Saved/Packages/M1-5/Windows/RA.exe`.

### 4.2 에디터 MCP (`unreal-mcp`, `http://127.0.0.1:8000/mcp`)
- 에디터가 열려 있을 때만 연결된다.
- **UEFN 포트 충돌**: 사용자가 UEFN(UnrealEditorFortnite)도 쓴다. UEFN이 켜져 있으면 8000번을 잡아서 MCP가 UEFN에 붙는다(ValkyrieEditor 같은 툴셋, Fortnite 경로가 보이면 UEFN이다). MCP 작업 전에 `Get-NetTCPConnection -LocalPort 8000 -State Listen`으로 주인이 `UnrealEditor`인지 확인한다. UEFN이면 거기서 아무것도 바꾸지 말고 사용자에게 UEFN을 닫아 달라고 한다. Gemini에게 MCP 작업을 넘기기 전에도 알린다.
- 객체 도구는 `editor_toolset.toolsets.object.ObjectTools`의 `get_properties`/`set_properties`이다. 점 경로로 배열 원소를 못 고치므로 배열 전체를 넣는다.
- **BP 기본값(CDO) 수정이 레벨에 놓인 액터에 안 퍼진다**: MCP로 `Default__X_C`(또는 컴포넌트 템플릿)를 고쳐도 열린 레벨의 기존 인스턴스는 옛 값을 가진다. 그 레벨을 저장하면 옛 값이 인스턴스 덮어쓰기로 굳고 PIE도 그 값을 쓴다(2026-11-26 테스트 012에서 이 때문에 "고쳐도 안 바뀌는" 일이 몇 번 반복됐다). `EditDefaultsOnly`는 `reset_properties`로 인스턴스를 되돌릴 수도 없다. BP 기본값을 바꾼 뒤에는 놓인 인스턴스 값을 `get_properties`로 확인한다. 다르면 액터를 지우고 BP에서 다시 놓은 뒤 저장하고, 에디터를 재시작한 다음 테스트를 요청한다. 동작이 "안 바뀌면" 수치를 다시 만지기 전에 진단용 `UE_LOG`부터 넣는다.
- MCP로 못 하는 것: 몽타주 `CompositeSections`·`Notifies` 읽기·쓰기(`slotAnimTracks`는 가능), 레벨·몽타주 새로 만들기(기존 에셋을 복제한다. 레벨은 `/Engine/Maps/Templates/Template_Default`), BehaviorTree 편집(조회 전용이라 BB·BT는 **사용자가 손으로 만들고** Claude가 MCP `list_nodes`·`get_properties`로 확인한다).
- 에디터 Python(`unreal.AnimationLibrary`)은 노티파이를 더하고 뺄 수 있지만 몽타주 섹션은 못 만든다. 섹션이 필요할 때 엔진 템플릿 `Templates/TP_ThirdPerson/Content/Variant_Combat/Anims/AM_ComboAttack.uasset`(섹션 3개)을 잠시 Content에 복사 → 복제 → 임시 파일 삭제로 해결했다.
- `UnrealEditor.exe RA.uproject -ExecutePythonScript=x.py`는 스크립트를 실행한 뒤 **에디터가 종료된다**. 그 뒤 보통 방법으로 다시 연다. MCP ProgrammaticToolset 샌드박스에는 `unreal` 모듈이 없다.
- MCP `import_file`은 기존 에셋을 덮어쓰지 않는다. DataTable을 CSV로 다시 만드는 순서는 `Architecture.md` "DataTable 원본은 CSV"에 있다. 가져온 뒤 **저장 단계를 빠뜨리지 않는다**(2026-11-26에 빠뜨려서 재시작 후 참조가 비었다).

---

## 5. 진행 현황 (2026-11-26 기준)

| 마일스톤 | 상태 | PR |
| :--- | :--- | :--- |
| M0 기반 | 완료 | #1~#11 |
| M1-1 플레이어 이동·회피·망치 3연타 | 완료. 마우스 조준(항상 커서를 보고, 공격은 클릭 순간 방향으로 고정) | #8·#14·#15 |
| M1-2 던전 격자 | 완료(모듈 액터 방식) | #16, 데이터 #17 |
| M1-3 지도·표식 조사·룬 기반·금 간 벽·층 구조 | 완료. 사용자 결정: 귀환 지점 = 1층 입구, 경계석 = 2층, 던전 전체가 지도 한 장(판매가 합산) | #18·#19·#20 |
| M1-4 귀환·판매·보관·재출정·거점 화면 | 완료, UI 위젯 구조 정리 포함 | #22·#23·#24·#25 |
| M1-5 패키지 빌드·M1 관문 | 완료(사용자가 패키지에서 관문 4개 통과) | #27 |
| 부순 금 간 벽 지도 유지·판매가 | 완료(사용자 테스트 전에 요청으로 머지) | #28 |
| M2-1 룬 6종·3중첩·3지선다 | 완료. 사용자 결정: 건너뛰기 없음, 출정당 전체 새로고침(n/m, 옛 광산 2회) | #29·#30·#31·#32 |
| M2-4 적 기반·피격 반응·AI·적 5종 | **진행 중**(아래 6장) | #33·#34·#35·#36 머지, 적 5종 진행 중 |
| M2-2·M2-3·M2-5·M2-6·M2-7, M3 | 대기 | — |

- NarshaMCP 플러그인 파일은 사용자 요청으로 main에 커밋했다(#26).
- 망치 3타 타격감: 히트 스톱 0.06초·배율 0.1, 카메라 줌 10%(#34). 공격 중 제자리(`ACombatChar::MoveBlockedTags`), 타별 밀림 배율 1/1/2(#35).

---

## 6. 지금 진행 중인 작업 — 광산 적 5종 (`feat-mine-enemies`)

- 브랜치 `feat-mine-enemies`, 마지막 커밋 `0dae802 feat: 광산 일반 적 5종 에셋·CSV·EnemyTable·테스트 012 구성`. 요청서 `Docs/Tasks/T018-mine-enemies-assets.md`.
- 그 뒤 허브 세션이 테스트 012 피드백을 받아 고친 것이 **아직 커밋되지 않은 채** 작업 트리에 있다.
    - 적 수치 데이터 테이블: `Public/Data/EnemyDataRow.h`, `Content/RA/Data/01_OldMine/EnemyData.csv` → `DT_Dungeon_OldMine_EnemyData`. 적은 항상 BP 기본값의 테이블 연결을 읽는다(레벨 인스턴스의 옛 참조 문제를 피하려고).
    - 공격 경로 표시: `AEnemyTelegraphAct`(`Public/Enemy/EnemyTelegraphAct.h`), `Content/RA/Enemy/Common/`(표시 BP·머티리얼). 공격 준비 동안 적 발밑에 반투명 빨간 범위.
    - 피격 후 역경직(1.2초 동안 이동·공격 금지), 준비 중 뒷걸음, 돌진 거리, 공격 대기 조정. 거미줄 거미: 5m 안이면 2.5m 물러남 → 0.5초 멈춤 → 발사 → 회복 0.3초 → 0.5초 멈춤.
    - 마지막 수정: 공격 방향은 **경로 표시가 나오는 순간 고정**된다. `Reaim After Windup` C++ 기본값을 끄고, 5종 공격 GA에서도 껐다. 빌드 성공, 플레이 확인 전.
    - 에셋: 적 5종 BP·GA, `BB_Enemy`, `BT_Enemy_Orbit`·`BT_Enemy_Ranged`, `Lvl_Test_MineEnemies`, 문서(`Architecture.md`, T018 요청서).
- **`AGENTS.md`의 미커밋 변경**(에디터 MCP "연결 확인·도구 범위·재시도" 3줄)은 허브 세션이 만든 것이 아니다. 허브는 이번 커밋에서 빼기로 했다. 누가 쓴 것인지, 넣을지 사용자에게 확인한다.
- `RA/.narshamcp/`, `RA/.claude/settings.local.json`도 추적되지 않은 로컬 파일이다. 커밋 대상인지 확인 전에는 넣지 않는다.

### 다음 단계
1. **머지 전 필수 테스트(사용자)**: `Content/RA/Test/012_MineEnemies/Lvl_Test_MineEnemies`에서 5종을 한 방씩 확인한다. 기대 결과는 T018 요청서 "완료 기준"과 아래 표를 본다. 적 기반이 M2·M3의 보스와 전투 보상에 쓰이므로 막는 테스트다.

    | 볼 것 | 기대 결과 |
    | :--- | :--- |
    | 공격 경로 표시 | 준비 동안 빨간 범위가 보이고, 표시가 나온 뒤에는 공격 방향이 바뀌지 않는다(옆으로 비키면 맞지 않는다) |
    | 박쥐 | 물러난 뒤 돌진해서 실제로 플레이어에게 닿고, 맞히면 체력 1 회복 |
    | 딱정벌레 | 1·2타 피해 절반, 3타 피니시를 한 번 맞은 뒤에는 온전한 피해 |
    | 거미줄 거미 | 위 거리 동작, 맞으면 2초 감속 |
    | 역경직 | 맞은 뒤 1.2초 동안 이동·공격이 멈춘다 |
    | 데이터 테이블 | `EnemyData.csv`를 고치고 Reimport하면 다음 플레이에 반영된다 |
    | 옛 광산 출정 | 칸마다 적 무리, 내비로 추적, 칸을 비우면 0.5 확률로 3지선다 |

    이상하면 로그 `[EnemyAI]`(공격 시작 줄의 준비 시간·뒷걸음 값)로 원인을 본다.
2. 테스트 통과 → `feat-mine-enemies`에 커밋(`AGENTS.md` 남의 변경은 제외) → PR → 에디터 닫기 → 머지 요청.
3. 머지 뒤 `Docs/Milestones.md`의 M2-4 줄(지금 "진행 중: 구조 `feat-enemy-base`…")을 완료로 고친다.
4. 다음 마일스톤 고르기: M2-2(창·방어구·소켓), M2-3(제작·보관함·상점), M2-5(배낭·안전 주머니·소비템), M2-6(정산·저장). 일정 위험 시 대응은 `Milestones.md` 끝의 "M2가 밀리면".

---

## 7. 남은 문제와 메모

- `DefaultGame.ini`에 옛 `[/Script/RA.RACharacter]` 구역이 남아 있다(정리 대상).
- 보스(M3-1) 전에: 모든 적 공격 GA가 `Ability.EnemyAttack`을 가져서, 공격이 여럿인 적은 `UEnemyAttackBTT` 기본 태그로 공격이 한꺼번에 나갈 수 있다. 하위 태그를 쓰거나 하나만 고르게 바꾼다.
- 층을 옮겼다 돌아오면 적이 다시 스폰된다(처치 기억 없음, 전투 보상은 칸당 1회라 반복 이득은 없다).
- 무기 메시 부착 코드는 아직 없다. 플레이어 사망 정산·구출은 M2-6.
- 그 밖의 알려진 제한은 `Architecture.md` "알려진 제한"에 있다.

---

## 8. 이 PC의 이전 세션 (참고)

데스크톱 앱 사이드바에서 열 수 있다. 다른 PC에서는 열리지 않으니 필요한 내용은 위에 옮겨 두었다.

| 세션 | 내용 | PR |
| :--- | :--- | :--- |
| 통합 작업 계획 | 허브 세션. 통합·검토·머지, 지금 적 5종 작업 중 | — |
| M2-4 적 기반 구조와 요청서 | 적 기반 구조, T014~T018 | #33 |
| M2-1 룬 확장 기반 구조와 요청서 | 룬 효과 액터·3지선다 구조, T009~T013 | #29 |
| M1-5 패키지 빌드와 M1 관문 확인 | 패키지 설정·빌드 | #27 |
| 부순 금 간 벽을 지도에 남기고 판매가에 반영 | 벽 유지·판매가 | #28 |
| 지도 정보 패널 위젯 분리 / WBP 정리 | 지도 정보 패널 | #25 |
| 지도·거점 화면 위젯 구조 변경 설계 | UI 구조 변경 | #24·#25 |
| M1-4 구조 설계와 Codex·Gemini 요청서 | 출정·귀환 구조, T004·T005 | #22 |
| M1-3 지도·표식 조사·룬 기반·금 간 벽 | M1-3 | #18 |

---

## 9. 다른 PC에서 이어갈 때 확인 목록

- [ ] 저장소를 받고 브랜치 상태 확인. 6장의 미커밋 변경은 **이 PC에만 있다**. 다른 PC에서 이어가려면 이 PC에서 먼저 커밋·푸시해야 한다.
- [ ] UE 5.8 설치 경로가 다르면 4.1 명령의 경로를 바꾼다.
- [ ] `.mcp.json`의 MCP 주소(`127.0.0.1:8000`) 확인, UEFN이 켜져 있지 않은지 확인.
- [ ] `gh auth status`로 GitHub 인증 확인.
- [ ] 세션을 저장소 루트에서 연다(그래야 `CLAUDE.md`가 읽힌다).
- [ ] 0장의 문장을 붙여 넣는다.
