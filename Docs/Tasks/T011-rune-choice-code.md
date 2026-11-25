# T011 임시 룬 3지선다 본문: 후보 추첨·서브시스템·룬 성소·선택 위젯
- 마일스톤: M2-1
- 담당: Codex
- 브랜치: `feat-rune-choice-code` (구조 PR `feat-rune-base`가 `main`에 머지된 뒤 `main`에서 만든다)
- 먼저 읽을 것: README.md 1장(이중 시드)·2장·5장, `Docs/Rules/Architecture.md`의 "임시 룬 3지선다" 결정, `UI: 지형만 NativePaint…` 결정(라벨은 WBP, C++는 값만), 아래 "구조"의 헤더 주석(동작 계약)

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/RuneChoicePoolDA.h` + `Private/Data/RuneChoicePoolDA.cpp`
- `RA/Source/RA/Public/Subsystem/RuneChoiceSubsys.h` + `.cpp`
- `RA/Source/RA/Public/Level/RuneShrineAct.h` + `.cpp`
- `RA/Source/RA/Public/Widget/RuneChoiceWdgt.h` + `.cpp`
- `RA/Source/RA/Public/Widget/RuneChoiceEntryWdgt.h` + `.cpp`
- `RA/Source/RA/Public/Framework/RAPC.h` (3지선다 위젯 프로퍼티·핸들러 선언, `EndPlay`) — 본문은 `RAPC.cpp` 끝의 빈 함수
- 참고: `UDungeonDefinitionDA::RuneChoicePool`(헤더만, 본문 없음)

선언과 시그니처는 바꾸지 않는다. 바꿔야 하면 먼저 보고한다(AGENTS.md 4장).

## 할 일
각 헤더 주석의 "동작 계약"이 기준이다.

1. **`URuneChoicePoolDA::DrawChoices`**: 비복원 가중 추첨. 같은 룬 항목 비중 합산, 최대 중첩 제외(`bExcludeMaxStacked`), `ChoiceCount`개.
2. **`URuneChoiceSubsys`**: `RequestRuneChoice`·`RequestCombatRewardChoice`·`ConfirmRuneChoice`·`SkipRuneChoice`·`EnsureChoiceStream`·`Deinitialize`. 폰의 룬 컴포넌트는 `FindComponentByClass<URuneCombatComp>()`. 시드는 `UDungeonSubsys::GetRunSeed()`가 바뀌면 그 값으로 다시 초기화한다(던전이 없으면 무작위 시드 한 번). 요청·확정·건너뛰기를 `LogRune`과 같은 수준의 로그(`LogTemp` 말고 파일 안 `DEFINE_LOG_CATEGORY_STATIC(LogRuneChoice, …)`)로 남긴다.
3. **`ARuneShrineAct`**: 생성자에서 `Root`·`Mesh`(엔진 `/Engine/BasicShapes/Cylinder`, `ADungeonMarkAct`와 같은 방식으로 색 머티리얼)·`InteractSphere`(반경은 `ADungeonMarkAct`의 조사 반경과 비슷하게, 겹침만) 구성. `CanInteract`·`Interact`·`HandleRuneChoiceResolved`·`ApplyColor`·`BeginPlay`(ReadyColor)·`EndPlay`(구독 해제).
4. **`URuneChoiceWdgt` / `URuneChoiceEntryWdgt`**: 항목 위젯 재사용, 버튼 바인딩과 해제, `SkipButton` 표시 여부, `StackFormat`(`FText::Format` 이름 인자). 아이콘은 `Icon.LoadSynchronous()`.
5. **`ARAPC`** (`RAPC.cpp`): `BeginPlay`에서 `URuneChoiceSubsys` 이벤트 구독, `EndPlay`에서 해제·위젯 정리. `HandleRuneChoiceRequested`·`HandleRuneChoiceResolved`는 헤더 주석대로(입력 모드·커서·멈춤). `OnAttack`·`OnDodge`·`OnInteract` 앞에서 `IsRuneChoiceOpen()`이면 무시한다. 지도가 떠 있을 때 3지선다가 오면 지도는 그대로 두고 위에 띄운다.
    - 멈춘 상태에서도 위젯 클릭이 되도록 위젯을 띄운 뒤 `SetPause(true)`를 부른다. 지금 `ARAPC`가 `bShouldPerformFullTickWhenPaused` 등 다른 설정을 쓰지 않는지 확인하고, 문제가 있으면 보고한다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Data/RuneChoicePoolDA.cpp`
- `RA/Source/RA/Private/Subsystem/RuneChoiceSubsys.cpp`
- `RA/Source/RA/Private/Level/RuneShrineAct.cpp`
- `RA/Source/RA/Private/Widget/RuneChoiceWdgt.cpp`
- `RA/Source/RA/Private/Widget/RuneChoiceEntryWdgt.cpp`
- `RA/Source/RA/Private/Framework/RAPC.cpp`
- 이 요청서의 "완료 보고" 칸

## 데이터
- 후보 풀·비중·후보 수는 `URuneChoicePoolDA` 에셋(T013)에서 온다. 문구는 WBP(T013)와 `StackFormat` 기본값. 코드에 룬 이름·수치를 적지 않는다.

## 완료 기준
- [x] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [x] 수치·룬 이름이 코드에 하드코딩되지 않음
- [x] 같은 RunSeed에서 같은 요청 순서면 같은 후보가 나온다 (코드 검토, 후보 풀과 중첩 상태 동일)
- [ ] 동작은 T013 테스트(`Content/RA/Test/010_RuneChoice`)에서 사용자 확인 필요

## 에디터에서 해야 할 일
- 없음. WBP·성소 BP·후보 풀·테스트 폴더는 T013(Gemini)이 만든다.

## 완료 보고 (수행자가 작성)

- 변경한 파일은 `Private/`의 `Data/RuneChoicePoolDA.cpp`, `Subsystem/RuneChoiceSubsys.cpp`, `Level/RuneShrineAct.cpp`, `Widget/RuneChoiceWdgt.cpp`, `Widget/RuneChoiceEntryWdgt.cpp`, `Framework/RAPC.cpp`와 이 요청서다.
- 검증
  - Visual Studio 프로젝트 파일 재생성 성공 (`Build.bat -projectfiles`, UE 5.8.4).
  - `RAEditor / Win64 / Development` 빌드 성공 (격리된 `feat-rune-choice-code` 작업 트리).
  - 생성과 빌드 로그에 기존 NarshaMCP 플러그인 의존성 경고가 남았다.
  - 후보 풀의 에셋 순서를 기준으로 비중을 합치고, 뽑힌 후보를 매번 제거한다. 같은 `RunSeed`에서 풀·중첩 상태·요청 순서가 같으면 같은 후보를 같은 순서로 뽑는다.
  - C++에서 `bShouldPerformFullTickWhenPaused`를 설정하는 코드가 없다. 일시정지 중 클릭과 선택 후 커서 조작은 사용자 확인이 필요하다.
- 동작 설명
  1. 살아 있는 플레이어가 룬 성소 범위에서 E를 누르거나, 전투 보상 코드가 `URuneChoiceSubsys::RequestCombatRewardChoice`를 호출한다.
  2. `URuneChoiceSubsys`가 폰의 `URuneCombatComp`에서 현재 중첩을 읽고 `RunSeed` 난수열로 후보 풀을 추첨한다. 던전 밖에서는 난수 시드로 시작한다. 한 번에 하나의 선택만 열 수 있다.
  3. `ARAPC`가 열려 있는 지도 위에 선택 화면을 올린다. 각 카드는 룬 이름·아이콘·현재/다음/최대 중첩·다음 단계 설명을 표시한다. 기본 설정에서는 화면을 띄운 뒤 일시정지하며, 선택 중에는 공격·회피·조사를 막는다.
  4. 카드를 클릭하면 `URuneCombatComp::AddRunTempRune`이 임시 룬을 추가하고 중첩을 갱신한다. 성소에서 받은 룬이면 성소가 사용 색으로 바뀌고 다시 조사할 수 없게 된다.
  5. 건너뛰기가 허용된 풀에서는 선택 없이 화면을 닫을 수 있다. 이때 성소를 다시 조사할 수 있다. 선택과 건너뛰기 모두 일시정지를 풀고 커서를 표시한 채 게임 입력으로 돌아간다.
- 조정 위치는 후보 풀 DA의 `Entries.Weight`, `ChoiceCount`, `bExcludeMaxStacked`, `bCanSkip`, 던전 DA의 `RuneChoicePool`, 성소 BP의 `OverridePool`·색·컴포넌트 기본값이다. 카드 표시 데이터는 룬 DA와 항목 WBP의 `StackFormat`에서, 화면 클래스·표시 순서·일시정지는 플레이어 컨트롤러 BP에서 지정한다.
- 테스트 없음: T013에서 `Content/RA/Test/010_RuneChoice`와 테스트 에셋을 구성한다. 사용자는 두 성소에서 각각 선택과 건너뛰기를 확인하고, 지도를 열고 E를 눌러 표시 순서와 선택 후 입력 복귀를 확인한다.
- `Architecture.md`의 3지선다 흐름은 구현과 일치한다. 통합 시 클래스 역할 표의 본문 T011 예정 표기와 T013 에셋 연결 현황을 갱신한다.
- T013에서 WBP와 후보 풀을 연결해야 한다. `RuneChoiceWidgetClass`가 비어 있으면 경고가 남고 대기 중인 요청을 화면에서 처리할 수 없다. 전투 보상 호출은 M2-4, 무기 소켓 제한은 M2-2에서 연결한다.
