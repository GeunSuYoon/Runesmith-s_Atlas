# T028 상점·대장간 화면 본문
- 마일스톤: M2-3
- 담당: Codex
- 브랜치: feat-town-shop-ui-code (main에 `feat-m2-3-structure`가 머지된 뒤 그 위에서)
- 먼저 읽을 것: README.md 4.1·5장·6.2, Docs/Rules/Architecture.md "거점 경제: 걸어 다니는 거점 + 시설 상호작용"

## 구조 (Claude가 미리 만든 파일)
- `Widget/TownShopWdgt.h/.cpp`, `Widget/TownShopEntryWdgt.h/.cpp`, `Widget/TownSellEntryWdgt.h/.cpp`, `Widget/TownForgeWdgt.h/.cpp`, `Widget/TownRecipeEntryWdgt.h/.cpp` (경로 앞부분 `RA/Source/RA/Public|Private/`)
- 기반(구현됨, 수정 금지): `Widget/TownFacilityWdgt.h/.cpp`, `Subsystem/TownSubsys.h`(API, 본문은 T026), `Data/ShopDefinitionDA.h`, `Data/RecipeDefinitionDA.h`
- 같이 쓰는 위젯(T027 담당, 수정 금지): `UTownItemGridWdgt`(상점 판매 페이지의 `ItemSellGrid`, `SetShop`만 부른다)

## 할 일
헤더 주석의 "동작 계약"대로 `// ---- 아래 본문은 T028` 아래 본문을 채운다. 선언·시그니처는 바꾸지 않는다.
- `UTownShopWdgt`: `OnFacilitySet`에서 상점 DA 캐스트·탭 버튼 연결·`ItemSellGrid->SetShop`. `RefreshFacility`에서 골드·누적 지출·다음 해금, 구매 줄(잠금 표시 포함), 판매 페이지 장비·룬 줄(`SellTargets`). 클릭 → `UTownSubsys::BuyItem`·`SellWeapon`·`SellArmor`·`SellRune`.
- `UTownShopEntryWdgt`, `UTownSellEntryWdgt`, `UTownRecipeEntryWdgt`: 값 채우기와 버튼 → 델리게이트.
- `UTownForgeWdgt`: 보이는 제작식 목록·막힌 이유·재료 보유 수, 제작 → `Craft` → 성공 시 `OnCrafted`.
- 등급 이름·색은 `UEquipmentDS::FindGrade`. 무기·방어구·룬 정의는 에셋 매니저 동기 로드(`UTownEquipWdgt.cpp`·`UTownEquipEntryWdgt.cpp` 방식).
- 줄 위젯은 다시 쓰고 수가 바뀔 때만 만들거나 지운다. 라벨은 WBP, C++는 값만. 코드에 상점·아이템·장비 이름 금지.

## 수정 가능한 파일
- `RA/Source/RA/Private/Widget/TownShopWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownShopEntryWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownSellEntryWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownForgeWdgt.cpp`
- `RA/Source/RA/Private/Widget/TownRecipeEntryWdgt.cpp`

## 데이터
- 없음. 막힌 이유 문구는 `UTownRecipeEntryWdgt::ReasonTexts`(WBP 기본값에서 Claude가 채운다).

## 완료 기준
- [x] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 잠긴 진열 줄은 조건 문구와 함께 보이고 살 수 없다 (사용자 확인 필요)
- [ ] 장착 중인 무기·방어구는 판매 목록에 나오지 않는다 (사용자 확인 필요)
- [ ] `UTownSubsys` 본문(T026)이 없어도 빌드되고 빈 목록으로 뜬다 (빌드 성공, 화면 확인은 아래 제한 참조)
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- (Claude) WBP: `WBP_Town_Shop`, `WBP_Town_ShopEntry`, `WBP_Town_SellEntry`, `WBP_Town_Forge`, `WBP_Town_RecipeEntry`.

## 완료 보고 (수행자가 작성)

- 변경한 파일
  - `RA/Source/RA/Private/Widget/`의 `TownShopWdgt.cpp`, `TownShopEntryWdgt.cpp`, `TownSellEntryWdgt.cpp`, `TownForgeWdgt.cpp`, `TownRecipeEntryWdgt.cpp`
- 검증 결과
  - UE 5.8.4 UnrealBuildTool로 Visual Studio 프로젝트 파일 재생성 성공. T028 작업 트리의 RA.sln 및 RA.slnx를 확인했다.
  - T026·T027 임시 구현 상태에서 RAEditor Win64 Development 빌드 성공. T028 위젯 5개를 컴파일하고 UnrealEditor-RA.dll을 링크했다.
- 동작 설명
  1. 시설 앞에서 E를 누르면 `ARAPC`가 시설 화면을 열고 `SetFacility`를 호출한다. 상점은 시설의 상점 DA를 읽고 구매·판매 탭과 아이템 판매 그리드를 연결한다.
  2. 상점은 골드·상점별 누적 지출·다음 해금 기준을 표시한다. 잠긴 진열 줄은 필요 지출을 표시하고 구매 버튼을 끈다. 정의가 없는 구매 줄은 숨겨 원래 진열 번호를 유지한다.
  3. 판매 탭에는 장착하지 않은 무기·방어구와 보유 영구 룬이 나온다. 판매가가 0인 줄은 판매 불가로 표시한다. 창고 아이템은 T027 그리드에서 판다.
  4. 대장간에는 해금된 제작식과 재료별 보유량·필요량, 골드 비용, 제작이 막힌 이유가 표시된다.
  5. 줄 버튼이 `UTownSubsys`에 구입·판매·제작을 요청한다. 성공하면 거점 상태 변경 이벤트로 목록이 갱신되고, 제작 성공 직후에는 연출용 `OnCrafted`를 호출한다. 구매품과 제작 결과는 창고에서 확인할 수 있다.
- 조정 위치
  - 상점 시설의 `FacilityData`에 연결한 상점 DA에서 `Entries[].RequiredSpent`, `bBuysItems`, `bBuysEquipment`를 설정한다. 아이템 DA에서 `BuyPrice`와 `SellPrice`, 프로젝트 설정 Game > Town에서 `EquipmentSellRatio`를 조정한다.
  - 제작식 DA에서 `GoldCost`, `Materials`, `bUnlockedByDefault`를 지정한다. 등급 표시에는 Equipment 설정의 `GradeTable`을 쓰며, 제작 불가 문구는 `WBP_Town_RecipeEntry`의 `ReasonTexts`에서 편집한다.
- 테스트 폴더
  - 통합 예정 경로는 `Content/RA/Test/016_TownEconomy`이다. Claude가 `Lvl_Test_TownEconomy`와 `GM_Test_TownEconomy`를 만들고 이 레벨의 GameMode Override를 연결한다. 거점 Pawn·PC는 통합 시 기존 거점 에셋을 사용할 수 있는지 확인한다. 이번 작업에서 생성하거나 재사용을 확정한 테스트 에셋은 없다.
  - Claude가 상점·대장간 WBP 5개와 줄 클래스를 연결한다. 상점 판매 페이지의 T027 그리드는 `Source=TownItems`, `Action=Sell`로 설정한다.
  - 사용자 PIE 확인. 상점에 E로 들어가 잠긴 진열의 조건과 버튼 상태를 확인한다. 구매로 해당 상점의 누적 지출이 기준에 이르면 줄이 해금되고 창고 수량과 골드가 갱신된다.
  - 판매 탭에서 장착 장비가 빠지고, 같은 보유 영구 룬이 여러 개면 개수만큼 줄이 보이는지 확인한다. 한 줄을 팔면 해당 물품만 줄고 골드는 늘며 누적 지출은 유지된다.
  - 대장간에 E로 들어가 부족한 재료와 잠긴 룬의 사유를 확인한다. 비용을 마련해 제작하면 골드·재료가 차감되고 창고에 결과물이 추가되며 제작 성공 연출이 한 번 재생된다.
- Architecture.md에 반영할 내용
  - 기존 M2-3 구조의 선언과 호출 흐름을 유지했다. 통합 시 T028의 본문 상태 표기를 갱신한다.
- 남은 문제
  - T026 임시 구현에서는 제작 목록이 비고 경제 요청에 실제 상태 변경이 없다. 상점 DA와 인벤토리를 연결하면 기존 데이터로 구매 줄이나 판매 불가 장비 줄을 표시할 수 있다. 이 점에서 완료 기준의 ‘빈 목록’과 헤더의 상점 진열·보유 장비 표시 계약이 다르다.
  - README 2장의 ‘부산물 자동 판매금’ 표현은 README 6.2·6.3의 상점 직접 판매 규칙과 다르다. 이번 화면은 M2-3 계약인 상점 직접 판매를 따른다.
