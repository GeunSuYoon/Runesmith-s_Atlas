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
- [ ] 빌드 성공: `"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" RAEditor Win64 Development "-Project=C:\GeunSu\RA\Runesmith-s_Atlas\RA\RA.uproject" -WaitMutex`
- [ ] 소스 전체에 `RAGameMode`, `RAPlayerController`, `RACharacter`, `LogTemplateCharacter`가 남아 있지 않다 (`Variant_*` 폴더와 리다이렉트 줄 제외)
- [ ] 에디터에서 `Lvl_TopDown`을 열었을 때 블루프린트 오류가 없고, PIE에서 클릭 이동이 이전처럼 동작한다
- [ ] 테스트 폴더: 동작을 바꾸지 않는 이름 변경이므로 만들지 않는다. 완료 보고에 "테스트 없음: 이름 변경만, Lvl_TopDown PIE로 확인"이라고 적는다

## 에디터에서 해야 할 일
- 에디터를 열어 `BP_TopDownGameMode`, `BP_TopDownController`, `BP_TopDownCharacter`의 부모 클래스가 새 이름으로 보이는지 확인한다. 에디터 MCP를 쓸 수 있으면 MCP로 확인하고, 아니면 사용자에게 확인을 요청한다.
- 리다이렉트로 불러온 블루프린트는 한 번 열어 저장(Resave)해 둔다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 테스트 폴더:
- Architecture.md에 반영할 내용: (`ARACharacter` → `APlayerChar` 상속 구조 변경)
- 남은 문제:
