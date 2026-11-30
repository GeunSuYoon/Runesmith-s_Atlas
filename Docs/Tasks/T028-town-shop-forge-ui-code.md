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
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 잠긴 진열 줄은 조건 문구와 함께 보이고 살 수 없다
- [ ] 장착 중인 무기·방어구는 판매 목록에 나오지 않는다
- [ ] `UTownSubsys` 본문(T026)이 없어도 빌드되고 빈 목록으로 뜬다
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- (Claude) WBP: `WBP_Town_Shop`, `WBP_Town_ShopEntry`, `WBP_Town_SellEntry`, `WBP_Town_Forge`, `WBP_Town_RecipeEntry`.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
