# T029 거점 경제 수치 초안 (제작식·재료·상점 진열·판매가)
- 마일스톤: M2-3 (M2-G 제작식·경제 루프)
- 담당: Gemini
- 브랜치: docs-town-economy-balance
- 먼저 읽을 것: README.md 4.1~4.3·5장·6.2·7.3, Docs/Rules/Architecture.md "거점 경제: 걸어 다니는 거점 + 시설 상호작용"·"탐사 배낭·아이템"·"장비 인스턴스와 룬 소켓", `Docs/Tasks/T022-inventory-assets.md` 완료 보고(부산물·소비템 가격), `RA/Content/RA/Data/Equipment/Grade.csv`, `RA/Content/RA/Data/01_OldMine/Enemy.csv`·`EnemyData.csv`

## 구조 (Claude가 미리 만든 파일)
- 데이터 형식: `URecipeDefinitionDA`(결과 종류·결과 ID·등급·골드·재료·처음부터 해금), `UShopDefinitionDA`(`FShopEntry`: 아이템 ID·필요 누적 지출 `RequiredSpent`), `UItemDefinitionDA`(`SellPrice`·`BuyPrice`·`MaxStack`·`MaxPerExpedition`·제작서 `UnlockRecipes`), `UTownDS::EquipmentSellRatio`(기본 0.45)
- 모두 DataAsset이라 CSV를 가져오지 않는다. **수치는 이 파일의 완료 보고에 표로 적고, Claude가 그 표로 에셋을 만든다.**

## 할 일
옛 광산 MVP 한 판(지도 판매가 대략 칸 5G × 20~28칸 + 표식 25G × 2~4 + 벽 15G × 0~3, 부산물 기대값은 T022 보고) 기준으로 아래 초안을 만든다. 근거(몇 번 출정해야 무엇을 만드는지)를 같이 적는다.

1. **재료 3종** `DA_Item_SteelIngot`(강철 주괴)·`DA_Item_ToughLeather`(질긴 가죽)·`DA_Item_RuneOre`(룬 원석), 분류 Material: `MaxStack`(보관함은 무제한이지만 던전 배낭 기준), `BuyPrice`, `SellPrice`(구매가보다 낮게).
2. **제작서 아이템**(분류 Recipe): 희귀 무기·희귀 방어구용 제작서 몇 종(`DA_Item_RecipeBook_<결과>_<등급>`), `SellPrice`(이미 해금돼 남는 장 판매가), 어느 제작식을 해금하는지. 던전에서 어떻게 얻는지(적 드롭·발견물 제안)도 적는다.
3. **제작식** (`DA_Recipe_<결과>_<등급>`): MVP 범위만 — 망치·창 일반/희귀, 가죽·판금 일반/희귀, 영구 룬 6종. 각 줄: 결과 종류·결과 ID(`Weapon:DA_Weapon_Hammer` 형식)·등급·골드·재료(아이템 ID × 개수)·처음부터 해금 여부(일반 망치·일반 가죽·일반 판금·파쇄 룬은 처음부터 권장, 창은 1번 의뢰 보상이라 처음부터 잠금)·`SortOrder`.
4. **상점 진열** `DA_Shop_Town`: 재료 3종·소비템 3종(회복 물약·탐지 조명탄·긴급 귀환 부적)의 순서와 `RequiredSpent`(누적 거래액 단계, 사용자 결정: 거래를 많이 할수록 품목이 늘어난다). 처음부터 살 수 있는 것과 나중에 열리는 것의 근거.
5. **장비 판매 비율** `EquipmentSellRatio`(0.40~0.50 중) 확인, 그리고 "제작 → 판매"를 반복해 골드가 늘어나는 경로가 없는지 계산(판매가 < 제작가, 재료 판매가 < 구매가, 상점 지출 해금을 판매로 부풀릴 수 없음).
6. `UTownDS::TestTownItems` 시험 지급 목록 제안(대장간·상점 판매를 한 번에 시험할 만큼).

## 수정 가능한 파일
- `Docs/Tasks/T029-town-economy-balance.md` (이 파일의 완료 보고 칸)

## 데이터
- 위 1~6을 완료 보고에 표로. 아이템·제작식 ID는 위 이름 규칙(`GenerateRules.md` 4장)을 따른다.

## 완료 기준
- [ ] 1~6의 표와 근거
- [ ] 무한 골드 경로 검토 결과
- [ ] 기존 문서·데이터와 어긋나는 점이 있으면 보고

## 에디터에서 해야 할 일
- (Claude) 완료 보고의 표로 재료·제작서 아이템 DA, 제작식 DA, `DA_Shop_Town`을 만들고 `DefaultGame.ini` `[/Script/RA.TownDS]`를 채운다.

## 완료 보고 (수행자가 작성)
- 수치 표:
- 근거:
- 무한 골드 검토:
- 남은 문제:
