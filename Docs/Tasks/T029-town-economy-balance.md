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
- [x] 1~6의 표와 근거
- [x] 무한 골드 경로 검토 결과
- [x] 기존 문서·데이터와 어긋나는 점이 있으면 보고

## 에디터에서 해야 할 일
- (Claude) 완료 보고의 표로 재료·제작서 아이템 DA, 제작식 DA, `DA_Shop_Town`을 만들고 `DefaultGame.ini` `[/Script/RA.TownDS]`를 채운다.

## 완료 보고 (수행자가 작성)
- **테스트 없음:** 문서·경제 수치 초안 작업(코드·바이너리 에셋 미변경).

### 0. 기준선 (옛 광산 MVP 1회 출정 수익 추정)
- **지도 판매가:** 방문 칸 `5G × 20~28칸(100~140G)` + 표식 `25G × 2~4개(50~100G)` + 부순 벽 `15G × 0~3개(0~45G)` = **150~285G** (일반 완주 평균 **~220G**)
- **부산물 판매가 (T022 기준):** 적 가중 평균 처치당 기대값 `~10.2G`(`Enemy.csv` 가중치 × T022 드롭 기대값). 기본 배낭 6칸 중 3~4칸 회수 기준 **80~140G** (평균 **~110G**, 가죽 방어구 착용 시 120~180G)
- **소비템 지출 (T022 기준):** 회복 물약 30G, 탐지 조명탄 40G, 긴급 귀환 부적 80G. 초반 출정 30~60G, 중반(희귀 장비·보스 도전) 100~170G.
- **1회 파밍 출정 순수익 (지도 + 부산물 판매 − 소비템):** 초반 **250~290G**, 중반 **180~250G**. (지도 보관 재출정 시 부산물만으로 소폭 흑자~본전 → 지도 판매와 보관 사이의 선택 유지)

---

### 1. 재료 3종 (`UItemDefinitionDA`, `Category = Material`)
- 권장 에셋 경로: `/Game/RA/Item/Material/DA_Item_<이름>`

| 에셋 ID | DisplayName | MaxStack (배낭) | MaxPerExpedition | BuyPrice | SellPrice | 판매/구매 비율 | 주 용도 |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| `Item:DA_Item_ToughLeather` | 질긴 가죽 | 10 | 0 | 20 | 8 | 40% | 가죽 방어구 주재료, 무기·판금 보조 재료 |
| `Item:DA_Item_SteelIngot` | 강철 주괴 | 10 | 0 | 25 | 10 | 40% | 무기(망치·창)·판금 방어구 주재료 |
| `Item:DA_Item_RuneOre` | 룬 원석 | 10 | 0 | 35 | 14 | 40% | 영구 룬 주재료, 희귀 등급 장비 마력 매개 |

- **근거:**
  - `MaxStack = 10`: 보관함은 스택 무제한이며, 던전 배낭에 들어올 경우 제작 단위(2~10개)를 한 칸에 담을 수 있게 설정.
  - `SellPrice = BuyPrice × 0.40`: 소비템 3종(T022, 40%)과 비율을 통일해 단순 매매 차익을 차단.
  - 단가 차등: 초반 파밍 진입용 가죽 방어구 재료(20G) < 무기·판금용 강철(25G) < 영구 룬·희귀 장비용 룬 원석(35G).

---

### 2. 제작서 아이템 4종 (`UItemDefinitionDA`, `Category = Recipe`)
- 권장 에셋 경로: `/Game/RA/Item/Recipe/DA_Item_RecipeBook_<결과>_<등급>`

| 에셋 ID | DisplayName | MaxStack | MaxPerExpedition | BuyPrice | SellPrice (중복 판매가) | UnlockRecipes |
| :--- | :--- | :---: | :---: | :---: | :---: | :--- |
| `Item:DA_Item_RecipeBook_Hammer_Rare` | 희귀 망치 제작서 | 1 | 0 | 0 | 60 | `Recipe:DA_Recipe_Hammer_Rare` |
| `Item:DA_Item_RecipeBook_Spear_Rare` | 희귀 창 제작서 | 1 | 0 | 0 | 60 | `Recipe:DA_Recipe_Spear_Rare` |
| `Item:DA_Item_RecipeBook_Leather_Rare` | 희귀 가죽 방어구 제작서 | 1 | 0 | 0 | 60 | `Recipe:DA_Recipe_Leather_Rare` |
| `Item:DA_Item_RecipeBook_Plate_Rare` | 희귀 판금 방어구 제작서 | 1 | 0 | 0 | 60 | `Recipe:DA_Recipe_Plate_Rare` |

- **근거 및 획득 경로 제안:**
  - `MaxStack = 1`: 던전 탐사 중 안전 주머니 1칸에 보호할 핵심 전리품의 무게감을 유지. 이미 해금되어 거점 보관함에 쌓이면 스택 제한 없이 보관 후 `60G`에 판매(고가 부산물 3~4개 수준, 지도 1장보다 낮아 과도한 골드 인플레이션 방지).
  - **주 획득처 (README 7.1.1):** 3층 보스 `광산 거대 거미` 처치 시 희귀 제작서 4종 중 1종 확정 드롭(균등 각 25%, 추후 미해금 우선 보정 가능).
  - **보조 획득처 제안 (보스 전 희귀 장비 체험·M2 관문 지원):**
    - 2층 `DiscoveryTable`에 `작업대 잔해` 또는 `고대 대장장이 궤짝` 발견물(발견물 비중 15~20%)을 추가해 희귀 제작서 1종을 드롭하거나,
    - 2층 상위 적(`광석 딱정벌레`·`거미줄 거미`) 드롭 테이블에 희귀 제작서 4종을 각 1%(합 4%) 저확률 추가.
  - *(참고: 일반 창은 README 7.3 기준 1번 의뢰 완료 시 `UTownSubsys::UnlockRecipe("Recipe:DA_Recipe_Spear_Common")`로 직접 해금하므로 별도 제작서 아이템을 두지 않았다. 의뢰 보상을 아이템 지급 방식으로 통일하려면 `DA_Item_RecipeBook_Spear_Common`(`SellPrice = 30`)을 추가한다.)*

---

### 3. 제작식 14종 (`URecipeDefinitionDA`)
- 권장 에셋 경로: `/Game/RA/Recipe/DA_Recipe_<결과>_<등급>` (영구 룬은 등급 없음 → `DA_Recipe_Rune_<이름>`)
- `GetCraftValue = GoldCost + Σ(재료 BuyPrice × 개수)`, 상점 판매가 = `FloorToInt(GetCraftValue × 0.45)`.

| 에셋 ID | SortOrder | OutputType | OutputId | OutputGrade | GoldCost | Materials (`ItemId × 개수`) | 총 제작가 | 상점 판매가 (45%) | bUnlockedByDefault | 비고 (해금 경로) |
| :--- | :---: | :---: | :--- | :---: | :---: | :--- | :---: | :---: | :---: | :--- |
| `Recipe:DA_Recipe_Hammer_Common` | 10 | `Weapon` | `Weapon:DA_Weapon_Hammer` | `Common` | 80 | `SteelIngot × 4`, `ToughLeather × 1` | 200G | 90G | `true` | 시작 해금 (소켓 2/영구 1) |
| `Recipe:DA_Recipe_Hammer_Rare` | 15 | `Weapon` | `Weapon:DA_Weapon_Hammer` | `Rare` | 180 | `SteelIngot × 8`, `ToughLeather × 2`, `RuneOre × 3` | 525G | 236G | `false` | `DA_Item_RecipeBook_Hammer_Rare` |
| `Recipe:DA_Recipe_Spear_Common` | 20 | `Weapon` | `Weapon:DA_Weapon_Spear` | `Common` | 80 | `SteelIngot × 4`, `ToughLeather × 1` | 200G | 90G | `false` | 1번 의뢰 보상 해금 |
| `Recipe:DA_Recipe_Spear_Rare` | 25 | `Weapon` | `Weapon:DA_Weapon_Spear` | `Rare` | 180 | `SteelIngot × 8`, `ToughLeather × 2`, `RuneOre × 3` | 525G | 236G | `false` | `DA_Item_RecipeBook_Spear_Rare` |
| `Recipe:DA_Recipe_Leather_Common` | 30 | `Armor` | `Armor:DA_Armor_Leather` | `Common` | 60 | `ToughLeather × 5` | 160G | 72G | `true` | 시작 해금 (이속+10%·배낭+2) |
| `Recipe:DA_Recipe_Leather_Rare` | 35 | `Armor` | `Armor:DA_Armor_Leather` | `Rare` | 150 | `ToughLeather × 10`, `RuneOre × 2` | 420G | 189G | `false` | `DA_Item_RecipeBook_Leather_Rare` |
| `Recipe:DA_Recipe_Plate_Common` | 40 | `Armor` | `Armor:DA_Armor_Plate` | `Common` | 65 | `SteelIngot × 4`, `ToughLeather × 1` | 185G | 83G | `true` | 시작 해금 (체력+50·피감 10%) |
| `Recipe:DA_Recipe_Plate_Rare` | 45 | `Armor` | `Armor:DA_Armor_Plate` | `Rare` | 160 | `SteelIngot × 9`, `RuneOre × 2` | 455G | 204G | `false` | `DA_Item_RecipeBook_Plate_Rare` |
| `Recipe:DA_Recipe_Rune_Break` | 100 | `Rune` | `Rune:DA_Rune_Break` | — | 70 | `RuneOre × 3` | 175G | 78G | `true` | 시작 시 `StartingUnlockedRunes` 포함 |
| `Recipe:DA_Recipe_Rune_Guard` | 110 | `Rune` | `Rune:DA_Rune_Guard` | — | 80 | `RuneOre × 4` | 220G | 99G | `true`* | `UnlockedRunes` 달성 전 `RuneLocked` |
| `Recipe:DA_Recipe_Rune_Fire` | 120 | `Rune` | `Rune:DA_Rune_Fire` | — | 80 | `RuneOre × 4` | 220G | 99G | `true`* | `UnlockedRunes` 달성 전 `RuneLocked` |
| `Recipe:DA_Recipe_Rune_Gust` | 130 | `Rune` | `Rune:DA_Rune_Gust` | — | 80 | `RuneOre × 4` | 220G | 99G | `true`* | `UnlockedRunes` 달성 전 `RuneLocked` |
| `Recipe:DA_Recipe_Rune_Lightning` | 140 | `Rune` | `Rune:DA_Rune_Lightning` | — | 80 | `RuneOre × 4` | 220G | 99G | `true`* | `UnlockedRunes` 달성 전 `RuneLocked` |
| `Recipe:DA_Recipe_Rune_Vampire` | 150 | `Rune` | `Rune:DA_Rune_Vampire` | — | 80 | `RuneOre × 4` | 220G | 99G | `true`* | `UnlockedRunes` 달성 전 `RuneLocked` |

- **\*영구 룬 `bUnlockedByDefault` 참고:** `UTownSubsys::GetVisibleRecipes` 계약(`TownSubsys.h` 98~100줄)상 "결과 룬이 잠긴 룬 제작식도 보이고 `RuneLocked`로 회색 표시"되므로, 영구 룬 6종 제작식은 모두 `bUnlockedByDefault = true`로 두고 실제 제작 가능 여부는 `FTownState::UnlockedRunes`(새 게임 시작은 `StartingUnlockedRunes = [Rune:DA_Rune_Break]` 1종뿐)로 제어한다. 그래야 M2-6에서 룬 해금률 100% → `UnlockRune` 호출만으로 즉시 제작할 수 있다.
- **출정 횟수 대비 성장 페이싱 근거 (파밍 1판 순수익 ~250~290G 기준):**
  - **1판 귀환 후:** 일반 가죽(160G) 또는 일반 판금(185G) 1벌 제작 + 다음 출정 물약 1~2개 구매 가능.
  - **2판 귀환 후:** 첫 영구 룬(175~220G) 추가 제작 또는 반대 계열 일반 방어구 장만 가능.
  - **3~5판 (희귀 제작서 확보 후):** 희귀 방어구(420~455G, 약 1.6~1.8판 파밍) 또는 희귀 무기(525G, 약 2판 파밍) 제작 가능. 사망 시 30% 소실 리스크가 있어도 2판 안팎이면 복구 가능한 수준으로 좌절감을 줄였다.

---

### 4. 상점 진열 `DA_Shop_Town` (`UShopDefinitionDA`)
- 권장 에셋 경로: `/Game/RA/Town/DA_Shop_Town`
- 설정: `DisplayName = "거점 상점"`, `bBuysItems = true`, `bBuysEquipment = true`

| 순서 | ItemId | 표시 이름 | BuyPrice | RequiredSpent (누적 지출) | 해금 시점 및 근거 |
| :---: | :--- | :--- | :---: | :---: | :--- |
| 1 | `Item:DA_Item_HealPotion` | 회복 물약 | 30G | **0** | 기본 생존 소비템. 첫 출정 준비부터 구매 가능해야 함. |
| 2 | `Item:DA_Item_ToughLeather` | 질긴 가죽 | 20G | **0** | 1판 귀환 직후 일반 가죽 방어구(5개 = 100G) 제작용. |
| 3 | `Item:DA_Item_SteelIngot` | 강철 주괴 | 25G | **0** | 1판 귀환 직후 일반 판금 방어구·무기(4개 = 100G) 제작용. |
| 4 | `Item:DA_Item_RuneOre` | 룬 원석 | 35G | **120** | 1판 귀환 후 일반 방어구 재료(100~120G) + 물약 1~2개(30~60G)를 구매하면 자연스럽게 해금 → 영구 룬·희귀 장비 제작 단계 진입. |
| 5 | `Item:DA_Item_Flare` | 탐지 조명탄 | 40G | **120** | 1회 탐사 경험 후 지도 표식·함정 정찰 효율을 높이는 중급 소비템으로 룬 원석과 함께 해금. |
| 6 | `Item:DA_Item_ReturnCharm` | 긴급 귀환 부적 | 80G | **300** | 약 2~3판 거래(일반 방어구 재료 + 룬 원석 + 소비템 누적 300G 이상) 시 해금. 사망 소실 0%인 초반 일반 장비 단계를 지나 소실 30% 희귀 장비·고급 전리품을 보호할 시점(README 4.3)에 맞춘 보험 아이템. |

---

### 5. 장비 판매 비율 및 무한 골드 경로 검토
- **`UTownDS::EquipmentSellRatio`:** **`0.45`** 유지 권장 (`README.md` 6.2의 40~50% 중앙값, `DefaultGame.ini` 기본값과 일치).
- **무한 골드 경로 검토 결과 (이상 없음):**
  1. **상점 구매 → 즉시 판매 (재료 3종·소비템 3종):** 모든 품목이 `SellPrice = 0.40 × BuyPrice`로 매 거래 **-60% 순손실**.
  2. **재료 구매 → 대장간 제작 → 장비/룬 판매:** 제작 비용 = `GetCraftValue()`, 판매가 = `FloorToInt(GetCraftValue() × 0.45)`로 모든 14개 제작식에서 매 사이클 **최소 55% 이상 순손실** (예: 희귀 망치 525G 제작 → 236G 판매, -289G).
  3. **던전 무료 획득 재료 → 제작 후 판매 vs 재료 직접 판매:** 재료 가치 합을 $M$, 제작 골드 비용을 $G$라 하면, 재료 직접 판매 수익은 $0.40M$, 제작 후 판매 순수익은 $\lfloor 0.45(M+G) \rfloor - G \le 0.45M - 0.55G$. 제작 후 판매가 유리하려면 $G < \frac{1}{11}M \approx 0.091M$이어야 하나, 본 초안의 모든 제작식은 $G / M$이 **52.2%(희귀 무기) ~ 66.7%(일반 무기·파쇄 룬)** 범위로 조건을 크게 상회한다. 따라서 무료 재료도 제작해서 팔면 무조건 손해다.
  4. **무기 영구 룬 분리 악용:** `UTownSubsys::SellWeapon`은 낀 영구 룬을 `OwnedRunes`로 되돌리고 무기 자체의 제작식 가격만 정산하므로 중복 정산 경로 없음.
  5. **소프트락 방지 무료 망치 반복 판매:** `SellWeapon`은 장착 중인 무기를 팔 수 없고, 일반 망치는 사망 소실 확률이 0%라 무료 지급 반복 불가.
  6. **상점 누적 지출(`ShopSpent`) 부풀리기:** 판매로 받은 골드는 `ShopSpent`에 합산되지 않음(`UTownSubsys::Sell*`). 구매 후 재판매로 `ShopSpent`를 억지 상승시키려면 지출 100G당 60G를 순손실로 소모하므로 착취 경로가 아니다.

---

### 6. `UTownDS::TestTownItems` 시험 지급 목록 제안
- `DefaultGame.ini`의 `[/Script/RA.TownDS]` (`bGrantTestItems=True` 개발 테스트 시, `StartingGold=0` 유지 기준):
  - 부산물 5종 전부 판매 시 **300G**, 중복 희귀 망치 제작서 1장 판매 시 **60G** → 총 **360G**를 상점 판매만으로 즉시 확보해 상점 1단계(120G)·2단계(300G) 해금, 대장간 제작(일반·희귀·룬), 장비 판매(45%), 출정 준비 칸(`MaxStack` 분할·`MaxPerExpedition=1` 제한)을 한 번에 검증할 수 있다.

| ItemId | Count | 시험 목적 |
| :--- | :---: | :--- |
| `Item:DA_Item_BugCarapace` | 5 | 부산물 판매 (50G) |
| `Item:DA_Item_OreShell` | 5 | 부산물 판매 (90G) |
| `Item:DA_Item_BatFang` | 6 | 부산물 판매 (42G) |
| `Item:DA_Item_SpiderLeg` | 6 | 부산물 판매 (48G) |
| `Item:DA_Item_ToughWeb` | 5 | 부산물 판매 (70G, 부산물 합 300G → 상점 2단계까지 해금 가능) |
| `Item:DA_Item_SteelIngot` | 12 | 일반/희귀 무기·판금 제작 시험 |
| `Item:DA_Item_ToughLeather` | 12 | 일반/희귀 가죽·무기 제작 시험 |
| `Item:DA_Item_RuneOre` | 8 | 영구 룬·희귀 장비 제작 시험 |
| `Item:DA_Item_HealPotion` | 4 | 출정 준비 칸 옮기기 + `MaxStack=3` 2칸 분할 확인 |
| `Item:DA_Item_Flare` | 2 | 출정 준비 칸 `MaxPerExpedition=1` 제한 확인 |
| `Item:DA_Item_ReturnCharm` | 2 | 출정 준비 칸 `MaxPerExpedition=1` 제한 확인 |
| `Item:DA_Item_RecipeBook_Hammer_Rare` | 2 | 1장은 `AddTownItems` 시 자동 해금 소비, 남은 1장은 보관함 잔존 및 상점 판매(60G) 확인 |
| `Item:DA_Item_RecipeBook_Plate_Rare` | 1 | `AddTownItems` 시 희귀 판금 제작식 자동 해금 소비 확인 |

---

### 남은 문제 (기존 문서·데이터·코드 정합성 보고)
1. **`README.md:173` — 일반 가죽/판금 방어구 해금 시점 불일치 — 근거: `Docs/Tasks/T029-town-economy-balance.md:16`**
   - `README.md` 7.3의 1번 의뢰 보상에 "창 제작서(일반), **가죽/판금 일반 제작서**"가 함께 적혀 있으나, `T029`에서는 일반 가죽·일반 판금을 처음부터 해금(`bUnlockedByDefault = true`)하도록 권장하고 있다. 본 초안은 T029 지시를 따랐으므로, 의뢰 보상 확정 시 `README.md` 7.3 문구 동기화가 필요하다.
2. **`README.md:33` 및 `RA/Source/RA/Public/Data/ItemDefinitionDA.h:14,65` — 부산물 자동 판매 구버전 문구 잔존 — 근거: `README.md:120,138`, `Docs/Rules/Architecture.md:233`**
   - 2026-11-30 결정으로 부산물 자동 판매가 폐기(창고 보관 후 상점 직접 판매)되었으나, `README.md` 2장(33줄)과 `ItemDefinitionDA.h`(14·65줄 주석)에 "부산물 자동 판매" 표현이 남아 있다.
3. **`README.md:147-149` — 부산물 한국어 표기 차이 (T022 기보고 사항) — 근거: `Docs/Tasks/T022-inventory-assets.md:96`**
   - `README.md` 7.1.1(`벌레 갑각`·`원석 껍질`·`박쥐 이빨`)과 실제 에셋(`벌레 껍질`·`광석 껍데기`·`박쥐 송곳니`) 간 표기 차이가 남아 있어 상점·창고 UI 노출 전 통일 여부 확인이 필요하다.
