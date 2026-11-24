# T001 템플릿 기본 클래스 이름 교체
- 마일스톤: M0-4
- 담당: Codex
- 브랜치: refactor-template-class-names
- 먼저 읽을 것: Docs/Rules/GenerateRules.md 1~2장, Docs/Rules/Architecture.md "클래스 구조"

## 할 일
TopDown 템플릿에서 생성된 기본 클래스 3개를 명명 규칙에 맞는 이름과 폴더로 옮긴다. 동작은 바꾸지 않는다.

| 지금 | 바꿀 이름 | 새 위치 (헤더 / 구현) |
| :--- | :--- | :--- |
| `ARAGameMode` (`RAGameMode.h/.cpp`) | `ARAGM` | `Public/Framework/RAGM.h` / `Private/Framework/RAGM.cpp` |
| `ARAPlayerController` (`RAPlayerController.h/.cpp`) | `ARAPC` | `Public/Framework/RAPC.h` / `Private/Framework/RAPC.cpp` |
| `ARACharacter` (`RACharacter.h/.cpp`) | `APlayerChar` | `Public/Player/PlayerChar.h` / `Private/Player/PlayerChar.cpp` |

세부 사항:
1. 클래스 이름, 생성자, `.generated.h` include, 파일 이름을 모두 바꾼다. 원래 파일은 지운다.
2. `APlayerChar`는 지금처럼 `ACombatChar`를 상속한다. `UCLASS(abstract)`도 유지한다.
3. `RAPlayerController.h`의 `DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, ...)`는 `LogRA`로 이름을 바꿔 `RA.h`에 두고, 정의(`DEFINE_LOG_CATEGORY`)는 `RA.cpp`로 옮긴다. 사용처도 함께 바꾼다.
4. **블루프린트가 깨지지 않게 리다이렉트를 넣는다.** `RA/Config/DefaultEngine.ini`의 `[/Script/Engine.Engine]` 섹션에 있는 기존 `ActiveClassRedirects` 3줄을 지우고, 아래 `[CoreRedirects]` 섹션으로 바꾼다. 옛 템플릿 이름(`TP_TopDown*`)에서도 새 이름으로 바로 가게 한다.
    ```ini
    [CoreRedirects]
    +ClassRedirects=(OldName="/Script/RA.RAGameMode",NewName="/Script/RA.RAGM")
    +ClassRedirects=(OldName="/Script/RA.RAPlayerController",NewName="/Script/RA.RAPC")
    +ClassRedirects=(OldName="/Script/RA.RACharacter",NewName="/Script/RA.PlayerChar")
    +ClassRedirects=(OldName="TP_TopDownGameMode",NewName="/Script/RA.RAGM")
    +ClassRedirects=(OldName="TP_TopDownPlayerController",NewName="/Script/RA.RAPC")
    +ClassRedirects=(OldName="TP_TopDownCharacter",NewName="/Script/RA.PlayerChar")
    ```
    `ActiveGameNameRedirects` 2줄은 그대로 둔다.
5. `Variant_Strategy/`, `Variant_TwinStick/`의 템플릿 코드는 수정하지 않는다. 이 폴더가 바꿀 클래스를 참조하고 있으면 수정하지 말고 보고한다.

## 수정 가능한 파일
- `RA/Source/RA/RAGameMode.h`, `RAGameMode.cpp`, `RAPlayerController.h`, `RAPlayerController.cpp`, `RACharacter.h`, `RACharacter.cpp` (삭제)
- `RA/Source/RA/Public/Framework/RAGM.h`, `RA/Source/RA/Private/Framework/RAGM.cpp` (신규)
- `RA/Source/RA/Public/Framework/RAPC.h`, `RA/Source/RA/Private/Framework/RAPC.cpp` (신규)
- `RA/Source/RA/Public/Player/PlayerChar.h`, `RA/Source/RA/Private/Player/PlayerChar.cpp` (신규)
- `RA/Source/RA/RA.h`, `RA/Source/RA/RA.cpp` (로그 카테고리)
- `RA/Config/DefaultEngine.ini` (리다이렉트만)

## 데이터
- 없음

## 완료 기준
- [x] 빌드 성공: `"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" RAEditor Win64 Development "-Project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -WaitMutex`
- [x] 소스 전체에 `RAGameMode`, `RAPlayerController`, `RACharacter`, `LogTemplateCharacter`가 남아 있지 않다 (`Variant_*` 폴더와 리다이렉트 줄 제외)
- [x] 에디터에서 `Lvl_TopDown`을 열었을 때 블루프린트 오류가 없고, PIE에서 클릭 이동이 이전처럼 동작한다
- [x] 테스트 폴더: 동작을 바꾸지 않는 이름 변경이므로 만들지 않는다. 완료 보고에 "테스트 없음: 이름 변경만, Lvl_TopDown PIE로 확인"이라고 적는다

## 에디터에서 해야 할 일
- 에디터를 열어 `BP_TopDownGameMode`, `BP_TopDownController`, `BP_TopDownCharacter`의 부모 클래스가 새 이름으로 보이는지 확인한다. 에디터 MCP를 쓸 수 있으면 MCP로 확인하고, 아니면 사용자에게 확인을 요청한다.
- 리다이렉트로 불러온 블루프린트는 한 번 열어 저장(Resave)해 둔다.

## 완료 보고 (수행자가 작성)
- 작업일: 2026-11-24
- 브랜치: refactor-template-class-names (origin/main 최신 상태에서 생성)
- 변경한 파일:
  - RA/Source/RA/RAGameMode.h/.cpp → Public/Framework/RAGM.h, Private/Framework/RAGM.cpp
  - RA/Source/RA/RAPlayerController.h/.cpp → Public/Framework/RAPC.h, Private/Framework/RAPC.cpp
  - RA/Source/RA/RACharacter.h/.cpp → Public/Player/PlayerChar.h, Private/Player/PlayerChar.cpp
  - RA/Config/DefaultEngine.ini: ActiveClassRedirects 3개를 CoreRedirects 6개로 교체. ActiveGameNameRedirects 2개 유지.
  - 이 작업 요청서: 완료 기준과 검증 결과 기록.
  - AGENTS.md: 사용자 추가 요청에 따라 프로젝트 파일 재생성 → 빌드 → 각 결과 보고를 공통 필수 절차로 명시.
  - .agents/ue-project-context.md: AGENTS.md의 UE 프로젝트 컨텍스트 지침에 따라 실제 파일과 설치 엔진으로 최초 생성.
- 로그: LogRA 선언(RA.h), 정의(RA.cpp), 사용처는 이미 존재했다. 중복 추가 없이 RAPC.h의 사용되지 않는 LogTemplateCharacter 선언만 제거했다.
- 검증:
  - 설치 엔진 5.8.4, RAEditor Win64 Development 빌드 성공 (Result: Succeeded).
  - RA/Source 전체에서 RAGameMode, RAPlayerController, RACharacter, LogTemplateCharacter 검색 결과 없음. Variant 코드의 해당 참조도 없음.
  - 변경 전후 소스를 이름/include 경로/옛 로그 선언만 치환해 비교하여 동작 코드가 동일함을 확인.
  - 클래스 3개의 abstract 지정, APlayerChar → ACombatChar 상속 유지.
  - 변경 소스·문서·설정 CRLF 확인, git diff --check 통과.
- 테스트 폴더: 테스트 없음: 이름 변경만, Lvl_TopDown PIE로 확인. 후속 검증에서 MCP로 PIE를 실행하고 실제 마우스 클릭 후 캐릭터 이동·정지를 확인했다. 단, 아래 부모 클래스 불일치로 새 C++ 클래스 경로의 런타임 검증은 아니다.
- 에셋 변경: MCP로 /Game/TopDown/Blueprints/BP_TopDownGameMode, BP_TopDownController, BP_TopDownCharacter를 컴파일(warnings_as_errors=true)하고 save_assets 성공을 확인했다. 저장 호출 후 Git 바이너리 변경은 없었다.
- Architecture.md에 반영할 내용 (Claude 다음 작업 전 검토):
  - ACombatChar 하위 ARACharacter를 APlayerChar (abstract, Public/Player/PlayerChar.h)로 교체하고 M0-4 교체 예정 표시 제거.
  - ARAGM (Public/Framework/RAGM.h), ARAPC (Public/Framework/RAPC.h)의 현재 이름/위치 반영.
- 예외 수정 근거: 사용자가 T001 기본 클래스 이름 변경을 명시적으로 요청했다. 동작·기반 인터페이스는 유지하며, 프로젝트 컨텍스트와 요청서 완료 보고를 추가했으며, 사용자 추가 요청으로 AGENTS.md의 빌드 검증 규칙도 수정했다.
- 남은 문제:
  - 후속 MCP 조회에서 BP_TopDownGameMode → /Script/Engine.GameModeBase, BP_TopDownController → /Script/Engine.PlayerController, BP_TopDownCharacter → /Script/Engine.Character임을 확인했다. 에디터 화면에서도 Character 부모를 확인했다. 요청서의 기존 C++ 클래스 상속 전제와 실제 에셋이 다르다. 리다이렉트가 적용될 기존 RA 부모 참조가 없으므로 새 C++ 클래스 연결 검증은 보류한다. 동작 유지 범위를 넘는 재부모화 및 기존 BP 입력/카메라 로직 정리는 수행하지 않았다.
  - 범위 밖 발견 사항: RA/Config/DefaultGame.ini의 [/Script/RA.RACharacter]에 FixedCameraPitch/FixedCameraDistance가 남아 있으나 현재 캐릭터에 해당 프로퍼티가 없다. 이번에는 수정하지 않았으며 후속 정리 검토가 필요하다.

### 에디터 후속 검증 (2026-11-24)
- 사용자 실행 에디터의 http://127.0.0.1:8000/mcp에 연결해 수행.
- BlueprintTools.get_parent, compile_blueprint(warnings_as_errors=true), AssetTools.save_assets 사용. 3개 모두 컴파일 오류·경고 없음, 저장 성공 반환.
- EditorAppToolset.StartPIE로 Lvl_TopDown을 실행하고 별도 PIE 창에서 바닥 좌클릭 → 이동 시작 → 이동·정지를 화면으로 확인.
- RA.log에서 Lvl_TopDown PIE 월드와 BP_TopDownGameMode_C 사용 확인. Error 및 Blueprint Runtime Error 검색 결과 없음.
- 검증 후 MCP StopPIE로 종료. 소스 변경이 없어 C++ 재빌드는 생략했다.
- 후속 결정 필요: 현재 BP 기반 템플릿을 유지할지, 별도 작업에서 새 C++ 부모로 이관하고 중복 입력·카메라 로직을 정리할지 검토한다.

### 프로젝트 파일 재생성 후 빌드 검증 (2026-11-24)
- UE 5.8.4의 공식 UnrealBuildTool에 `-projectfiles -project=RA/RA.uproject -game -rocket -progress`를 전달해 Generate Visual Studio project files와 동일한 프로젝트 파일 생성 기능 실행: Result: Succeeded.
- 생성 후 RAEditor Win64 Development 빌드: Result: Succeeded (Target is up to date).
- 생성 시 VS 2022가 .NET 10 C# 프로젝트를 지원하지 않는다는 안내가 있었다. 게임 솔루션 생성은 성공했고 Automation_RA 솔루션은 VS 2026 대상으로 생성되었다.
- 생성된 솔루션과 자동 생성물은 기존 .gitignore에 의해 제외되며 커밋하지 않았다.

### 동작 설명 (T001 구현 범위)

아래는 T001의 이름 변경 작업에 대한 설명이다. 이후 M1-1에서 추가된 WASD·회피·공격 구현은 이 작업의 변경 사항이 아니며, 현재 동작은 Architecture.md와 해당 후속 작업을 기준으로 한다.

- **시작 조건:** 에디터나 게임이 기존 RA 또는 TP_TopDown 클래스 이름을 참조하는 에셋을 로드할 때 적용된다. 별도 플레이어 입력으로 발동하는 기능은 추가하지 않았다.
- **처리 흐름:**
  1. 엔진이 DefaultEngine.ini의 [CoreRedirects]에 등록된 클래스 이름 대응을 읽는다.
  2. 로드하는 참조가 RAGameMode / RAPlayerController / RACharacter 또는 대응하는 TP_TopDown 이름이면 각각 /Script/RA.RAGM / RAPC / PlayerChar로 해석한다.
  3. 새 이름의 C++ 클래스는 옮겨진 Public/Private 경로에서 빌드된다. APlayerChar의 ACombatChar 상속과 abstract 지정, 기존 함수 본문은 T001에서 유지했다.
  4. 해당 클래스를 사용하는 인스턴스는 기존 동작을 계속 수행한다. 리다이렉트는 엔진 기본 클래스를 상속하는 블루프린트를 자동으로 재부모화하지 않는다.
- **결과:** 소스의 클래스명과 include 경로가 규칙에 맞게 바뀐다. 기존 클래스 참조를 새 이름으로 연결할 수 있으며, 플레이어에게 보이는 신규 기능이나 게임 수치 변경은 없다. T001 시점의 Lvl_TopDown 클릭 이동 검증은 통과했다.
- **조정 위치:** T001에서 새로 노출한 게임플레이 수치는 없다. 이름 대응은 RA/Config/DefaultEngine.ini의 [CoreRedirects]에서 관리하며 에디터 밸런스 조정 항목이 아니다. 기존 수치·입력 설정은 변경하지 않았다.
- **제한:** T001 검증 당시 TopDown 블루프린트 3개가 엔진 기본 클래스를 직접 상속했으므로, 해당 PIE 결과만으로 새 C++ 클래스 사용 경로나 기존 RA 부모 참조의 리다이렉트 로드를 검증한 것은 아니다. 앞의 부모 조회 결과는 당시 기록이다. T001 이후 Claude가 후속 조치로 BP_TopDownGameMode의 부모를 ARAGM으로 교체했고, 그 결과가 Architecture.md "블루프린트 연결 현황"에 기록되어 있다. 캐릭터·컨트롤러는 템플릿 블루프린트를 재부모화하지 않고 T002에서 별도 블루프린트를 만든다. 이번 보고 보완에서는 코드·에셋·아키텍처를 변경하지 않았다.

### 함께 수정한 공통 규칙의 적용

- **언제:** 코드 또는 빌드 설정을 변경한 작업의 완료 검증 시 적용한다. 문서만 수정한 이번 보완은 문서 정합성을 확인한다.
- **누구에게:** 이 프로젝트의 모든 에이전트에 적용하며, 기존 대화를 재개하거나 새 대화에서 작업할 때도 따른다.
- **어떻게:** RA.uproject의 Generate Visual Studio project files 또는 동일한 공식 생성 명령을 먼저 실행하고, 성공 후 RAEditor / Win64 / Development를 빌드한다. 완료 보고에 생성과 빌드 결과를 각각 적으며, 자동 생성물은 직접 편집하거나 커밋하지 않는다.
- **이번 보완 검증:** 기존 T001 구현·검증 기록 및 현재 Architecture.md와 대조했다. 테스트 없음: 완료 보고 문서만 보완했으며 게임 동작이나 빌드 설정은 바꾸지 않았다.
