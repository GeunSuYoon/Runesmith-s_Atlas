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
- [ ] `Build.bat -projectfiles` 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장, 각각 보고)
- [ ] 수치·룬 이름이 코드에 하드코딩되지 않음
- [ ] 같은 RunSeed에서 같은 요청 순서면 같은 후보가 나온다 (코드 검토)
- [ ] 동작은 T013 테스트(`Content/RA/Test/010_RuneChoice`)에서 사용자 확인

## 에디터에서 해야 할 일
- 없음. WBP·성소 BP·후보 풀·테스트 폴더는 T013(Gemini)이 만든다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명: (AGENTS.md 6장 "동작 설명". 시작 조건 / 처리 흐름 / 결과 / 조정 위치 / 제한)
- 테스트 폴더: 테스트 없음: 에셋이 없어 T013에서 확인한다.
- Architecture.md에 반영할 내용:
- 남은 문제:
