# T039 밸런스 1차 (보스 패턴 수치 포함)
- 마일스톤: M3-3 밸런스 1차 + M3-G 보스 패턴 수치
- 담당: Gemini
- 브랜치: feat-m3-3-balance (`feat-m3-3-freeze`에서 갈라 시작한다)
- 먼저 읽을 것: README.md 4~7장, Docs/Rules/Architecture.md "적 기반·피격 반응·AI", "보스·의뢰", "거점 경제", "장비 인스턴스와 룬 소켓", "귀환·구출 정산과 저장", Docs/Rules/GenerateRules.md 1.3

## 구조 (Claude가 미리 만든 파일)
- 없음. 코드는 고치지 않는다. 수치 원본(CSV)과 이 파일만 다룬다.

## 할 일
목표 체감(README 8장 3주차 완료 기준): **새 저장으로 시작해 광산 1-1(경계석) → 창 제작 → 1-2(거대 거미) 완료까지 출정 4~6회, 출정 1회 5~8분.** 일반 망치 + 파쇄로도 1층을 무사 귀환할 수 있고, 보스는 판금 일반 + 회복 물약 2~3개면 이길 수 있어야 한다.

1. **현재 수치 표 정리:** 아래 "데이터"의 원본을 읽어 지금 값과 문제점(너무 쉬움·어려움, 경제가 막히는 지점)을 표로 적는다. 플레이어 기준 수치는 `RA/Content/RA/Data`에 없는 것(플레이어 능력치 `DT_Player_InitStats`, 무기 DA 타별 배율, 아이템 DA 가격, 제작식 비용, 상점 진열)도 Architecture.md 표·이전 요청서(T025·T029·T032·T035)에서 읽어 함께 판단한다.
2. **경제 흐름 시뮬레이션:** 출정 1회 예상 수입(지도 판매가 = 칸 5G·표식 25G·벽 15G, 부산물 판매가 × 드롭 확률 × 처치 수)과 지출(물약·재료·창 제작비)을 표로 계산해, 창 제작·판금 일반 제작·영구 룬 1개 제작까지 출정 몇 번이 걸리는지 적는다.
3. **CSV 수정:** 고칠 값은 원본 CSV를 직접 고친다(열·행 이름은 바꾸지 않는다). 바꾼 셀마다 이전 값 → 새 값과 이유를 완료 보고에 적는다.
4. **에셋 안 수치 제안:** CSV 원본이 없는 값(무기 DA, 아이템 DA 가격, 제작식 DA, 상점 DA, 보스 GA BP 기본값, `DA_Dungeon_OldMine` 판매가 계수·`RuneChoiceRerolls`, 격자 프리셋 외 DA 값)은 고치지 말고 "에셋 경로 / 프로퍼티 / 지금 값 → 제안 값 / 이유" 표로 적는다. Claude가 통합하면서 넣는다.
5. **보스 패턴 수치(M3-G):** 거대 거미 근접·돌진·거미집·소환 GA(Architecture.md "블루프린트 연결 현황"의 `GA_Enemy_GiantSpider_*` 행)의 배율·준비·회복·쿨다운·비중·거리, 체력(EnemyData `GiantSpider` 행)을 검토한다. 체력은 CSV에서, GA 값은 4번 표로 제안한다. 보스전 목표 시간(예: 60~120초)을 먼저 정하고 그에 맞춘다.

## 수정 가능한 파일
- `RA/Content/RA/Data/01_OldMine/*.csv`, `RA/Content/RA/Data/Enemy/*.csv`, `RA/Content/RA/Data/Armor/Stat.csv`, `RA/Content/RA/Data/Equipment/Grade.csv`, `RA/Content/RA/Data/Item/Stat.csv`, `RA/Content/RA/Data/Rune/Stack.csv`, `RA/Content/RA/Data/Rune/Unlock.csv`
- `Docs/Tasks/T039-balance-pass-1.md` (완료 보고 칸)
- 줄바꿈 CRLF 유지. `.uasset`은 만들거나 고치지 않는다(Reimport는 Claude가 한다).

## 데이터
- 적: `01_OldMine/EnemyData.csv`(적 5종 + `GiantSpider` 능력치·AI·공격 수치, 실제로 쓰이는 원본), 드롭 `Enemy/*Drop.csv`, 적 GE 수치 `Enemy/Stat.csv`. (`Enemy/*Stats.csv`는 EnemyData 전의 옛 초기화 테이블이다 — 쓰이는지 확인해 완료 보고에 적고 고치지 않는다)
- 던전: `01_OldMine/GridPreset.csv`·`BossGridPreset.csv`(칸 수·적/발견물 확률·금 간 벽), `Enemy.csv`(적 비중), `Discovery.csv`, `Mark.csv`
- 장비: `Equipment/Grade.csv`, `Armor/Stat.csv`
- 룬: `Rune/Stack.csv`(중첩별 수치), `Rune/Unlock.csv`(해금률)
- 아이템: `Item/Stat.csv`(회복 물약 비율)

## 완료 기준
- [x] 1~2번 표(현재 수치·경제 시뮬레이션) 작성
- [x] 3번 CSV 수정과 변경 목록(이전 → 새 값, 이유)
- [x] 4번 에셋 수치 제안 표
- [x] 5번 보스 패턴 수치(목표 시간·CSV 변경·GA 제안 표)
- [x] CSV 열 구조가 그대로고 CRLF 유지
- [x] 테스트 없음: 데이터 수치만 바꾼 작업 (확인은 Claude 통합 후 사용자 플레이테스트)

## 에디터에서 해야 할 일
- (Claude가 통합 때) 바뀐 CSV 4종(`01_OldMine/EnemyData.csv`, `Item/Stat.csv`, `Rune/Stack.csv`, `Rune/Unlock.csv`)에 대응하는 DataTable·CurveTable(`DT_Dungeon_OldMine_EnemyData`, `CT_Item_Stat`, `CT_Rune_Stack`, `DT_Rune_Unlock`)을 Reimport하고 저장, 4번·5번 표 값을 DA·BP에 넣는다.

## 완료 보고 (수행자가 작성)
- **테스트 없음:** 데이터 수치(CSV) 및 밸런스 검토 작업(코드·바이너리 에셋 미변경, 확인은 Claude 통합 후 사용자 플레이테스트).
- **변경한 파일:**
  - `RA/Content/RA/Data/01_OldMine/EnemyData.csv` (CRLF, 36열 구조 유지)
  - `RA/Content/RA/Data/Item/Stat.csv` (CRLF, 2열 구조 유지)
  - `RA/Content/RA/Data/Rune/Stack.csv` (CRLF, 4열 구조 유지)
  - `RA/Content/RA/Data/Rune/Unlock.csv` (CRLF, 2열 구조 유지)
  - `Docs/Tasks/T039-balance-pass-1.md` (완료 기준 체크 및 완료 보고 작성)

---

### 1. 현재 수치 표 및 문제점 진단

#### 1-1. 플레이어·무기·방어구·소비템 기준 수치
| 구분 | 대상 | 현재 값 (수정 전) | 체감·밸런스 진단 |
| :--- | :--- | :--- | :--- |
| 플레이어 능력치 | `DT_Player_InitStats` | MaxHealth `100`, AttackPower `10`, DR `0`, MoveSpeed `500` | 기본값 적정. 1층 맨몸 생존 가능. |
| 플레이어 회피·피격 | `GA_Player_Dodge` / `BP_PlayerChar.HitReactComp` | 회피 `400cm / 0.25s / CD 0.8s`, 피격 무적 `0.8s` | 판금 + 수호 룬 조합에서 피격 무적 `0.8s`가 다수 적 포위 리스크를 과도하게 낮춤 → `0.65s` 소폭 축소 제안(4번 표). |
| 무기 2종 | `DA_Weapon_Hammer` / `DA_Weapon_Spear` | 망치 `1.0 / 1.0 / 1.6` (합 `36`, 파쇄1 포함 `45.6`), 창 `0.8 / 0.8 / 1.4` (합 `30`, 파쇄1 포함 `38.4`, 3타 대시 `300cm/0.18s`) | **문제:** 창이 망치와 같은 몽타주(`AM_Player_HammerCombo`)를 써 공속 이점이 없는데 콤보 피해가 `-16.7%` 낮아, 1-1 의뢰 보상 후 `200G`로 제작 시 화력 역체감 발생 → `0.9 / 0.9 / 1.5` 제안(4번 표). |
| 방어구 2종 | `Armor/Stat.csv` & `Equipment/Grade.csv` | 가죽 이속 `1.1~1.2`, 배낭 `+2/+3/+4/+4/+4`; 판금 체력 `+50~160`, 피감 `0.1~0.3`, 소실 `0/15/30/50/70%` | README 4.1·4.2·6.3과 완전 일치. 판금 일반(HP 150, 피감 10%, EHP 166.7) 기준 보스전 진입 곡선 적절. 유지. |
| 회복 물약 | `Item/Stat.csv` (`CT_Item_Stat`) | `HealPotion.HealRatio = 0.35` (구매가 `30G`, 스택 `3`) | 판금 일반(HP 150) 기준 1병 `52.5` 회복(보스 돌진 21.9의 2.4대분). `0.40`(60 회복, 근접 3.7대/돌진 2.75대)로 소폭 상향해 2~3병 지참 체감 개선. |

#### 1-2. 옛 광산 적 5종 + 보스 (`01_OldMine/EnemyData.csv` · `Enemy.csv` · `Enemy/*Drop.csv`)
| 적 (비중) | 현재 HP / ATK / DR / SPD | AttackRange / 쿨다운 | 망치+파쇄1(45.6) 처치 타수 | 드롭 기대값 | 진단 |
| :--- | :---: | :---: | :---: | :---: | :--- |
| `MineWorm` (30%) | `60 / 11 / 0 / 280` | `220 / 1.5s` | 5타 (1콤보+2타) | `8.0G` | 가장 흔한 적인데 5타 필요 → `55`로 낮춰 깔끔한 4타(1콤보+1타) 처치로 1~2층 템포 개선. |
| `OreBeetle` (20%) | `60 / 12 / 0(껍질 0.5) / 180` | `150 / 1.3s` | 6타 (2콤보) | `15.3G` | 3타 껍질 파괴 기믹과 2콤보 처치 리듬이 정확히 맞음. 유지. |
| `MineBat` (20%) | `35 / 9 / 0 / 360` | `200 / 1.2s` | 3타 (1콤보) | `7.9G` | 빠른 소형 적, 타격 시 체력 1 회복(`Enemy/Stat.csv` README 일치). 유지. |
| `MineSpider` (20%) | `50 / 10 / 0 / 340` | `250 / 1.5s` | 4타 (잔여 HP `4.4`) | `9.6G` | **문제:** 망치+파쇄1 풀콤보(45.6) 후 체력 `4.4`가 남아 불필요한 추가 1타 발생. 보스 2페이즈 소환 시 정리 템포도 늘어짐 → `45`로 조정해 1콤보 깔끔 처치. |
| `WebSpider` (10%) | `40 / 8 / 0 / 300` | `800 / 1.6s` | 3타 (1콤보) | `12.6G` | 원거리 감속(0.6배, 2초) 교란형으로 비중 10%·체력 40 적정. 유지. |
| `GiantSpider` (보스) | `450 / 18 / 0.1 / 320` | `900` (GA 4종 별도) | EHP `500` | `80G` + 희귀 제작서 평균 `1.4장` | 체력 `450`(12-02 사용자 너프)은 소환 포함 75~100초 목표에 부합. 단 `AttackRange = 900`과 근접 `260` 사이 공백으로 쿨다운 대기 중 제자리 멈춤, 2페이즈 소환 12초 주기 과밀 → 5번에서 조정. |

> **옛 `Enemy/*Stats.csv` 사용 여부 확인:** `CombatChar.cpp:48-54`(`InitStatsTable`)가 먼저 실행된 뒤 `EnemyChar.cpp:127`(`ApplyEnemyData`)가 `DT_Dungeon_OldMine_EnemyData`(`01_OldMine/EnemyData.csv`)의 `MaxHealth·Health·AttackPower·DamageReduction·MoveSpeed`로 즉시 덮어쓴다. 따라서 `Enemy/*Stats.csv` 5개는 `EnemyData` 행이 비어 있을 때만 동작하는 레거시 폴백 테이블이며 실제 광산 출정에서는 덮어써진다(요청서 지시대로 수정하지 않음).

#### 1-3. 던전 프리셋 (`GridPreset.csv` · `BossGridPreset.csv`) 및 룬 (`Rune/Stack.csv` · `Rune/Unlock.csv`)
| 구분 | 현재 수치 요약 | 진단 |
| :--- | :--- | :--- |
| 던전 격자 | 1·2층 각 4×4, 평균 `12.3칸/층`(1~2층 합 `24.6칸`), 전투 칸 `50~55%`(층당 ~5.8칸, 적 ~11.5마리), 성소 `20~22%`(층당 ~2.3개), 표식 1층 2 + 2층 3, 금 간 벽 층당 1 | 1~2층 완주 약 `5~6.5분`, 보스 포함 `6.5~8분`으로 목표(5~8분)에 정확히 부합. 유지. |
| `Rune/Stack.csv` | `Fire.BurnDamage = 0.1`(초당 2 dmg, 3초 6 dmg), `Fire.ExplosionDamage = 1.0`(10 dmg), `Gust.CollisionDamage = 0.3`(3 dmg), `Lightning.ChainDamage = 0.5`(5 dmg) | **문제:** 파쇄(1중첩 3타 +9.6, 3중첩 충격파 8 dmg 광역) 대비 불꽃 화상 도트·폭발, 돌풍 충돌 피해, 벼락 연쇄 피해가 지나치게 낮아 2~3중첩 빌드 체감이 약함 → 3번에서 상향. |
| `Rune/Unlock.csv` | `Guard·Fire·Gust = 0.35`(3회), `Lightning = 0.25`(4회), `Vampire = 0.2`(5회) | **문제:** MVP 4~6회 출정 목표에서 일반 무기(임시 소켓 1칸)로 흡혈 5회 귀환은 보스 클리어 전 해금이 거의 불가 → `Vampire = 0.25`(4회, 3중첩 0.75 < 1.0으로 1회 즉해금 방지 유지)로 상향. |

---

### 2. 경제 흐름 시뮬레이션

#### 2-1. 출정 유형별 1회 예상 수입·지출
- **지도 판매가:** 칸 `5G` · 표식 `25G` · 부순 벽 `15G` (`DA_Dungeon_OldMine`)
- **부산물 기대값:** 적 비중(`Enemy.csv`) × 드롭 기대값(`*Drop.csv`) × 판매가 = 처치당 가중 평균 **`10.22G`** (`0.3×8.0 + 0.2×15.3 + 0.2×7.88 + 0.2×9.6 + 0.1×12.6`). 퀵슬롯 3칸이 소비템을 분리하므로 배낭 6칸으로 1~2층 드롭의 ~80~85% 회수 가능.

| 출정 유형 | 방문 칸 / 표식 / 벽 | 지도 판매가 | 처치 수 / 부산물 수입 | 의뢰·보스 추가 | 소비템 지출 | 1회 순수익 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **A. 1층 안전 귀환 (초반)** | 10칸 / 1.5표식 / 0.5벽 | `95G` (70~120) | ~9마리 / `85G` | `0G` | `0G` (물약 미지참) | **`~180G`** |
| **B. 1~2층 완주 (경계석·파밍)** | 20칸 / 3.5표식 / 1.5벽 | `210G` (165~255) | ~18마리 / `150G` | `0G` | `30~60G` (물약 1~2) | **`~300~330G`** |
| **C. 1~3층 보스 토벌 (1-2 최초)** | 22칸 / 3.5표식 / 1.5벽 | `220G` (보관 시 0) | ~18마리 / `150G` | 독니 `80G` + 의뢰금 `200G` | `90G` (물약 3) | **`~560G`** (지도 보관 시 `340G`) |
| **D. 보관 지도 보스 재출정** | (보관 지도 재사용) | `0G` (보관 유지) | ~10마리 / `100G` | 독니 `80G` + 중복 제작서 `~84G` | `90~170G` (물약+부적) | **`~94~174G`** |

#### 2-2. 새 저장(`StartingGold = 0`, 일반 망치+파쇄) 기준 마일스톤 도달 출정 횟수
- **목표 제작 비용 (T029 기준):** 일반 판금 `185G`(철4·가죽1·65G), 일반 가죽 `160G`, 일반 창 `200G`(철4·가죽1·80G), 영구 룬 `220G`(원석4·80G, 파쇄 `175G`), 회복 물약 `30G`, 상점 해금 `120G`(룬 원석·조명탄) / `300G`(긴급 귀환 부적).

| 출정 | 목표 행동 & 장비 | 획득 총수입 | 누적 지출 / 제작 결과 | 누적 상점 지출 | 잔여 골드 | 룬 해금률 (0.35 기준) |
| :---: | :--- | :---: | :--- | :---: | :---: | :---: |
| **1회차** | 1층 탐색·무사 귀환 (맨몸·망치+파쇄) | `~185G` | 철4(100)+가죽1(20)+제작65 = **일반 판금 제작 (185G)** | `120G` (룬 원석·조명탄 해금) | `~0G` | 35% |
| **2회차** | 1~2층 완주 · **경계석 기록 → 의뢰 1-1 완료** | `~360G` | 일반 창 제작서 해금 → 철4(100)+가죽1(20)+제작80 = **일반 창 제작 (200G)** + 물약 3개(90G) | `330G` (귀환 부적 해금) | `~70G` | 70% |
| **3회차** | 1~2층 파밍 (판금 일반 + 창/망치 + 물약 2개 사용) | `~360G` | **첫 영구 룬 해금(100%)** → 원석4(140)+제작80 = **영구 룬 1개 제작 (220G)** + 물약 3개(90G) | `560G` | `~120G` | **100% 해금** |
| **4회차** | 1~3층 **거대 거미 토벌 → 의뢰 1-2 완료 (MVP)** | `~650G` | 판금 일반 + 물약 2~3개로 격파. 희귀 제작서 1~2장 획득 → **희귀 방어구(420~455G) 또는 희귀 무기(525G) 제작 가능** | `800G+` | `~200G+` | 다음 룬 35% |

- **도달 출정 요약:**
  - **판금 일반 제작:** **1회** 출정 후 즉시 가능 (`185G`).
  - **창 일반 제작 (1-1 완료):** **2회** 출정 후 즉시 가능 (`200G`).
  - **영구 룬 1개 제작:** 해금률 3회 귀환(`0.35 × 3`) + 비용 `220G` → **3회** 출정 후 제작 가능.
  - **1-2 거대 거미 완료 (MVP):** 순항 시 **4회**, 중간 1~2회 사망(구출) 포함 **5~6회** → **목표 4~6회 출정에 정확히 일치.**
- **무한 골드 경로 재검토:** 모든 재료·소비템 `SellPrice = 0.40 × BuyPrice`, 장비·룬 `EquipmentSellRatio = 0.45`, 의뢰금 1회 한정, 보스 소환 거미 `bSummonsDropLoot = false` → 무한 골드·반복 파밍 착취 경로 없음.

---

### 3. CSV 변경 목록 (4개 파일, 열·행 구조 및 CRLF 유지)

| 파일 | 행 | 열 | 이전 값 | 새 값 | 이유 |
| :--- | :--- | :--- | :---: | :---: | :--- |
| `01_OldMine/EnemyData.csv` | `MineWorm` | `MaxHealth` | `60` | `55` | 최다 출현 적(30%). 망치+파쇄1(45.6) 기준 5타 → 깔끔한 4타(1콤보+1타) 처치로 1~2층 진행 템포 개선 |
| `01_OldMine/EnemyData.csv` | `MineSpider` | `MaxHealth` | `50` | `45` | 망치+파쇄1 풀콤보(45.6) 후 잔여 HP 4.4 남던 현상 제거 + 보스 2페이즈 소환 거미 1콤보 정리 체감 개선 |
| `01_OldMine/EnemyData.csv` | `GiantSpider` | `AttackRange` | `900` | `780` | 돌진·거미집 `PatternMaxRange(780)`와 일치시켜 원거리 쿨다운 대기 멈춤 감소 및 능동적 추적 유도 |
| `01_OldMine/EnemyData.csv` | `GiantSpider` | `MeleeHitRange` / `MeleeHitRadius` | `180` / `90` | `200` / `100` | (보스 GA는 `bApplyEnemyDataAttack=false`라 직접 쓰지 않으나, 4번 표 근접 GA 제안값과 기준선 동기화) |
| `Item/Stat.csv` | `HealPotion.HealRatio` | `1` | `0.35` | `0.4` | 판금 일반(HP 150) 기준 52.5 → 60 회복(보스 근접 3.7대/돌진 2.75대분). 물약 2~3개 보스전 안정성 확보 |
| `Rune/Stack.csv` | `Fire.BurnDamage` | `1` / `2` / `3` | `0.1` / `0.1` / `0.1` | `0.15` / `0.2` / `0.2` | 기본 공격력 10 기준 초당 2 dmg(3초 6 dmg)로 지나치게 약했던 화상 도트를 초당 3/4 dmg(9/12 dmg)로 보강 |
| `Rune/Stack.csv` | `Fire.ExplosionDamage` | `3` | `1.0` | `1.5` | 3중첩 공명 화염 폭발을 10 → 15 광역 피해로 상향해 공명 체감 강화 |
| `Rune/Stack.csv` | `Gust.CollisionDamage` | `2` / `3` | `0.3` / `0.3` | `0.6` / `0.6` | 적 충돌 3 → 6 dmg, 3중첩 벽 충돌(×2) 6 → 12 dmg로 상향해 2~3중첩 돌풍 가치 확보 |
| `Rune/Stack.csv` | `Lightning.ChainDamage` | `3` | `0.5` | `0.8` | 3중첩 연쇄 번개(2명) 5 → 8 dmg로 파쇄 3중첩 충격파(`0.8`)와 공명 화력 균형 맞춤 |
| `Rune/Unlock.csv` | `DA_Rune_Vampire` | `ProgressPerReturn` | `0.2` | `0.25` | 일반 무기(임시 1칸) 해금 5회 → 4회로 단축해 4~6회 MVP 범위 내 해금 가능화 (3중첩 0.75 < 1.0 유지) |

> **변경하지 않은 CSV (검토 완료):** `01_OldMine/GridPreset.csv`, `BossGridPreset.csv`, `Enemy.csv`, `Discovery.csv`, `Mark.csv`, `Enemy/*Drop.csv`(6종), `Enemy/Stat.csv`, `Equipment/Grade.csv`, `Armor/Stat.csv` — 목표 분량(5~8분)·경제 곡선(4~6회)·README 명세와 일치해 유지.

---

### 4. 에셋 안 수치 제안 (Claude 통합 시 DA·BP 적용)

| 에셋 경로 | 프로퍼티 | 지금 값 | 제안 값 | 이유 |
| :--- | :--- | :---: | :---: | :--- |
| `/Game/RA/Weapon/Spear/DA_Weapon_Spear` | `Steps[0~2].DamageMultiplier` | `0.8 / 0.8 / 1.4` | **`0.9 / 0.9 / 1.5`** | 망치와 같은 몽타주 속도를 쓰면서 합계 배율이 3.0 vs 3.6(-16.7%)로 너무 낮아 1-1 보상·200G 제작 매력이 떨어짐. 3.3(-8.3%)으로 올려 사거리·3타 대시 장점 부각 |
| `/Game/RA/Player/BP_PlayerChar` | `HitReactComp.InvincibleDuration` | `0.8` | **`0.65`** | 판금+수호 룬 조합에서 0.8초 무적이 다수 적 포위 리스크를 과도하게 완화(T025 지적). 초반 맨몸 생존성을 해치지 않는 선에서 소폭 축소 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Melee` | `PatternMaxRange` | `260` | **`300`** | 중근거리(260~300cm)에서 근접 불가로 보스가 쿨다운 대기하며 멈추는 공백 구간 축소 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Melee` | `HitRange` / `HitRadius` | `180` / `90` | **`200` / `100`** | 1.8× 확대된 보스 체격 및 `PatternMaxRange = 300`과 판정 일관성 확보 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Charge` | `PatternMinRange` / `PatternMaxRange` | `220` / `900` | **`260` / `780`** | `EnemyData.csv` `AttackRange = 780`과 일치, 근접(0~300)과 260~300 구간만 자연스럽게 중첩 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Charge` | `Cooldown` / `RecoveryTime` | `4.5` / `1.1` | **`4.0` / `1.15`** | 원거리 대기 시간 축소 + 돌진 회피 후 플레이어 3연타 풀콤보 반격 창 확실히 보장 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Web` | `PatternMaxRange` / `Cooldown` | `900` / `7.0` | **`780` / `8.0`** | `AttackRange = 780` 일치 + 2페이즈 소환 거미와 겹칠 때 장판 과밀 방지 |
| `/Game/RA/Enemy/GiantSpider/BP_Enemy_GiantSpider_Web` | `LifeSpan` | `10.0` | **`8.5`** | 쿨다운 8.0초와 맞춰 최대 1~2세트만 겹치게 유지, 이동 불가 상태 방지 |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Summon` | `Cooldown` / `RecoveryTime` | `12.0` / `0.8` | **`16.0` / `1.0`** | 12초 주기 소환은 2페이즈가 잡몹 정리 루프로 늘어짐. 16초로 늘려 잡몹 처리 후 보스 본체 딜타임 확보, 소환 직후 회복 1.0초로 본체 압박 여지 제공 |

- **유지 확인 에셋 (변경 불필요):** `DA_Dungeon_OldMine`(판매가 `5/25/15`, `RuneChoiceRerolls = 2`), `DA_Item_*`(부산물·재료·소비템 가격), `DA_Recipe_*` 14종, `DA_Shop_Town`(`RequiredSpent` `0/120/300`), `DA_Quest_OldMine_Boss`(`RewardGold = 200`).

---

### 5. 보스 패턴 수치 (M3-G: 광산 거대 거미)

- **보스전 목표 시간:** **75 ~ 105초** (목표 범위 60~120초 중앙).
  - **일반 무기(망치/창 + 파쇄1) + 판금 일반(HP 150, DR 10%) + 회복 물약 2~3개:**
    - 보스 `MaxHealth = 450`, `DR = 0.1` → **EHP = `500`**. (12-02 사용자 너프 `450` 유지)
    - **1페이즈 (HP 450 → 225, EHP 250):** 패턴 회피 후 반격 실효 DPS ~`7.5~8.3` → **약 30~33초**.
    - **페이즈 전환 연출 (`LS_Boss_GiantSpider_Phase2`):** 도약 + 포효 **약 2.5초**.
    - **2페이즈 (HP 225 → 0, EHP 250 + 소환 2~3웨이브):** `Summon` 쿨다운 `16초`, 소환 `MineSpider` HP `45`(망치+파쇄1 1콤보 처치)로 조정. 잡몹 처리(~15초) + 보스 본체 딜(~40~45초) → **약 55~60초**.
    - **합계 예상 시간:** **약 87~95초 (1분 30초 내외)**. 희귀 무기+3중첩 공명 기준 **약 45~55초**.
  - **생존 검증 (판금 일반 HP 150, DR 10% + 회복 물약 0.4 × 2~3개 = 총 유효 풀 270~330 HP):**
    - 근접 `18 × 0.9 = 16.2 dmg` (물약 2개 기준 ~16.7대 허용), 돌진 `24.3 × 0.9 = 21.9 dmg` (~12.3대 허용), 소환 거미 `7.2~9 dmg`.
    - 90초 전투 중 실수 10~12회까지 회복 물약 2~3개로 안정 대응 가능 → 목표 체감 충족.
- **CSV 변경:** `01_OldMine/EnemyData.csv` `GiantSpider` 행 `MaxHealth = 450` 유지, `AttackRange = 900 → 780`, `MineSpider` `MaxHealth = 50 → 45`.
- **GA 4종 최종 제안 수치 요약 (4번 표와 동일):**

| 패턴 GA | 배율 (실피해) | 준비 / 회복 / 쿨다운 | 비중 | 거리 (`Min~Max`) | 주요 고유 수치 (제안 반영) |
| :--- | :---: | :---: | :---: | :---: | :--- |
| `GA_Enemy_GiantSpider_Melee` | `1.0` (`18`) | `0.55 / 0.75 / 2.0` | `3.0` | `0 ~ 300` | `HitForwardOffset 60`, `HitRange 200`, `HitRadius 100` |
| `GA_Enemy_GiantSpider_Charge` | `1.35` (`24.3`) | `0.85 / 1.15 / 4.0` | `2.0` | `260 ~ 780` | `ChargeDistance 850`, `ChargeDuration 0.50`, `ChargeOvershoot 180` |
| `GA_Enemy_GiantSpider_Web` | `0` (감속 0.6×) | `0.75 / 0.85 / 8.0` | `1.5` | `180 ~ 780` | `HazardCount 3`, `Scatter 280`, `MaxActive 6`, 장판 `Radius 180`·`LifeSpan 8.5` |
| `GA_Enemy_GiantSpider_Summon` | `0` (체력 ≤50%) | `0.90 / 1.00 / 16.0` | `4.0` | `0 ~ 제한없음` | `MineSpider 2 : WebSpider 1`, `SummonCount 2`, `MaxAlive 3`, `Radius 350` |

---

### 6. 남은 문제
- `BT_Enemy_Chase` 공용 사용으로 인한 보스 쿨다운 대기 현상은 `AttackRange(780)`·근접 `PatternMaxRange(300)`·돌진 `Cooldown(4.0)` 조정으로 크게 줄였으나, 플레이어가 310~780cm에 머문 상태에서 돌진·거미집·소환이 모두 쿨다운에 걸리면 잠시 대기할 수 있다(`Architecture.md` 알려진 제한 — 플레이테스트에서 여전히 거슬리면 보스 전용 BT 분리를 검토).
- `Leather.DodgeCooldownRatio`는 회피 쿨다운 배율 속성 미연결 상태(`Architecture.md` 알려진 제한)라 가죽 방어구 밸런스는 현재 이동 속도 + 배낭 칸 보너스 기준으로만 체감된다.
- 통합 후 실제 PIE 플레이테스트(M3-4)에서 1층 3마리 방 난이도와 보스 2페이즈 소환 압박을 확인해 2차 미세 조정이 필요하면 반영한다.
