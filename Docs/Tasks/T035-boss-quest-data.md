# T035 광산 거대 거미·광산 의뢰 수치
- 마일스톤: M3-1 (M3-G)
- 담당: Gemini
- 브랜치: feat-m3-1-boss-data
- 먼저 읽을 것: README.md 4장(무기·방어구), 6.2(경제), 7.1.1(광산 거대 거미), 7.3(1번 의뢰·지도 판매가), Docs/Rules/Architecture.md "적 기반·피격 반응·AI"·"보스·의뢰 (M3-1)"·"DataTable 원본은 CSV", `RA/Source/RA/Public/Data/EnemyDataRow.h`, `Data/EnemyDropRow.h`, `GAS/Ability/EnemyAttackGA.h`(패턴 선택 칸), `EnemyChargeGA.h`·`EnemyMeleeGA.h`·`EnemyHazardGA.h`, `Enemy/EnemyHazardAct.h`, `Data/QuestDefinitionDA.h`

## 구조 (Claude가 미리 만든 것)
- 보스는 `AEnemyChar` BP 하나(`BP_EnemyGiantSpiderChar`)에 공격 GA 3개(근접 `UEnemyMeleeGA`, 돌진 `UEnemyChargeGA`, 거미집 `UEnemyHazardGA`)를 단다. `UEnemyAttackBTT`가 지금 쓸 수 있고 거리 조건(`PatternMinRange`~`PatternMaxRange`)에 맞는 것 하나를 `PatternWeight` 비중으로 고른다. BT는 기존 `BT_Enemy_Chase`(사거리 = 적의 `AttackRange`, 그 안에서 패턴 선택).
- 보스 공격 GA는 `bApplyEnemyDataAttack` = false라 EnemyData 행의 공격 열을 쓰지 않는다. **공격 수치는 GA BP 기본값**이다(아래 표 2).
- 보스는 보스층(2×1 격자: 입구 + 보스방, 칸 한 변 1600cm) 보스방 중심에 혼자 나온다. 처치하면 그 칸에 귀환 지점이 생긴다.
- 의뢰 `DA_Quest_OldMine`: 조건 = 경계석(`BoundaryStone`) 1개 기록 + 거대 거미 1마리 처치 + 무사 귀환. 보상 = 의뢰 완료금(지도 판매가에 더함) + 창 제작서(일반) 1장(창고로, 들어오며 `DA_Recipe_Spear_Common` 해금). 완료 화면 문구(MVP 완료).
- 희귀 제작서 4종(`DA_Item_RecipeBook_{Hammer,Spear,Leather,Plate}_Rare`)은 보스 드롭으로 얻는다(2026-12-02 사용자 결정). 상점 임시 진열은 통합 때 지우고 `BuyPrice`를 0으로 되돌린다.

## 할 일
1. `RA/Content/RA/Data/01_OldMine/EnemyData.csv`에 `GiantSpider` 행을 더한다(열 순서 그대로). 능력치(체력·공격력·피해 감소·이동 속도)·AI 거리(`AttackRange`는 가장 먼 패턴 거리 이상)·피격 반응(보스는 경직·밀림을 거의 받지 않게: `StaggerDuration`·`HitRecoveryDuration`·`PushDistance`를 0 또는 아주 작게)을 정한다. 공격 열은 쓰이지 않으니 0이나 근접 값으로 채우고 그렇다고 적는다.
2. `RA/Content/RA/Data/Enemy/GiantSpiderDrop.csv`(새 파일, 형식은 `WebSpiderDrop.csv`): 희귀 제작서 4종(`Item:DA_Item_RecipeBook_Hammer_Rare` 등) + 고가 부산물 1종(`Item:DA_Item_GiantSpiderFang`, 새 아이템 — 이름·판매가 제안). 한 번 잡을 때 제작서가 평균 몇 장 나오는지, 4종을 모두 모으는 데 몇 번 잡아야 하는지 근거를 적는다.
3. 완료 보고에 아래 표를 채운다(Claude가 BP·DA에 넣는다).
   - 표 1 보스 공통: `DetectRadius` 등은 CSV로 가므로 생략. `bRequireLineOfSight`, 슈퍼 아머(`DefaultOwnedTags`에 `State.StaggerResist`를 넣을지) 제안.
   - 표 2 패턴 3종: 각 패턴의 `DamageMultiplier`·`WindupTime`·`RecoveryTime`·`Cooldown`·`PatternWeight`·`PatternMinRange`·`PatternMaxRange`, 근접 `HitRange`·`HitRadius`, 돌진 `ChargeDistance`·`ChargeDuration`·`ChargeOvershoot`(EnemyChargeGA.h 칸 이름 확인), 거미집 `HazardCount`·`HazardScatterRadius`·`CastRange`·`MaxActiveHazards`, 장판 BP `Radius`·`LifeSpan`·`PulseInterval`, 감속 GE `SetByCaller.Duration`(PulseInterval보다 조금 길게). 감속 비율은 기존 `WebSpider.SlowRatio`(0.6)를 그대로 쓴다.
   - 표 3 의뢰·아이템: `DA_Quest_OldMine.RewardGold`, 창 제작서(일반) `DA_Item_RecipeBook_Spear_Common`의 `SellPrice`(제작서가 남을 때 판매가, 희귀 제작서 60G 참고), 거대 거미 독니 `SellPrice`, 의뢰 완료 화면 제목·본문 문구 초안(한국어).
4. 기준: 보스전 1~2분, 일반 무기(망치·소켓 2)로도 회피만 잘하면 이길 수 있다(README 3장 "기본 공격과 회피만으로 모든 필수 전투 통과"). 판금·희귀 장비면 확실히 쉬워진다. 지도 판매가(칸 5G·표식 25G·벽 15G), 희귀 제작 비용(`Data/Recipe` 쪽 T029 값, 제작식 DA), 상점 진열 해금(누적 120G·300G)과 비교해 의뢰 완료금이 경제를 깨지 않는지 검토한다.
5. 줄바꿈 CRLF, 숫자 형식은 기존 CSV와 같게.

## 수정 가능한 파일
- `RA/Content/RA/Data/01_OldMine/EnemyData.csv` (`GiantSpider` 행 추가만)
- `RA/Content/RA/Data/Enemy/GiantSpiderDrop.csv` (새 파일)
- `Docs/Tasks/T035-boss-quest-data.md` (완료 보고)

## 데이터
- Claude가 통합 때: `DT_Dungeon_OldMine_EnemyData` Reimport, `DT_Enemy_GiantSpider_Drop` 가져오기, 보스 BP·GA BP·장판 BP·의뢰 DA·아이템 DA에 표 값 입력.

## 완료 기준
- [x] CSV 형식이 기존 테이블 구조와 맞는다(열 이름·순서, 아이템 ID 형식 `Item:DA_Item_...`)
- [x] 표 1~3을 모두 채우고 값마다 근거를 적었다
- [x] 경제·난이도 검토 결과를 적었다

## 에디터에서 해야 할 일
- (Claude가 통합 때) 위 "데이터" 항목 (`DT_Dungeon_OldMine_EnemyData` Reimport, `DT_Enemy_GiantSpider_Drop` 가져오기, `DA_Item_GiantSpiderFang`·`DA_Item_RecipeBook_Spear_Common`·`DA_Quest_OldMine`·`BP_EnemyGiantSpiderChar`·공격 GA 3종·`BP_Enemy_GiantSpider_Web`에 아래 표 값 입력)

## 완료 보고 (수행자가 작성)
- **테스트 없음:** 데이터 CSV 및 수치 초안 작업(코드·바이너리 에셋 미변경).
- **변경한 파일:**
  - `RA/Content/RA/Data/01_OldMine/EnemyData.csv` — `GiantSpider` 행 추가 (기존 36열 순서·형식 준수, CRLF)
  - `RA/Content/RA/Data/Enemy/GiantSpiderDrop.csv` — 새 파일 생성 (희귀 제작서 4종 + `DA_Item_GiantSpiderFang`, CRLF)
  - `Docs/Tasks/T035-boss-quest-data.md` — 완료 기준 체크 및 완료 보고 작성

---

### 표 1. 보스 공통 (`BP_EnemyGiantSpiderChar` & `EnemyData.csv` `GiantSpider` 행)

> `DetectRadius`(1600)·`LoseTargetRadius`(2400)·`AttackRange`(900)·능력치(`MaxHealth` 600, `AttackPower` 18, `DamageReduction` 0.1, `MoveSpeed` 320)·피격 반응(`StaggerDuration` 0, `HitRecoveryDuration` 0, `PushDistance` 0, `PushDuration` 0.15)은 `EnemyData.csv`의 `GiantSpider` 행에서 적용된다.
> `EnemyData.csv`의 공격 열(`DamageMultiplier`~`ProjectileMaxDistance`)은 보스 GA 3종 모두 `bApplyEnemyDataAttack = false`이므로 **사용되지 않는다**(만약을 대비해 `ClampMin`을 만족하는 근접·돌진 기준값으로 채웠다).

| 항목 (프로퍼티) | 제안 값 | 근거 |
| :--- | :--- | :--- |
| `bIsBoss` | `true` | `UEnemyEncounterSubsys::OnBossChanged` 및 보스 체력 바(`UBossHealthBarWdgt`) 표시 |
| `DisplayName` | `광산 거대 거미` | README 7.1.1 기준 보스 체력 바·의뢰 처치 조건 표시 이름 |
| `BehaviorTree` | `BT_Enemy_Chase` | 기존 추적형 BT 재사용 (`AttackRange = 900` 안에서 `UEnemyAttackBTT`가 패턴 선택) |
| `bRequireLineOfSight` | `false` | 1600×1600 단일 보스방에서 문틀·장식물 등에 시야가 잠시 가려져 어그로가 풀리거나 공격이 끊기는 현상 방지 |
| `DefaultOwnedTags` | `Team.Enemy`, `State.StaggerResist` | **`State.StaggerResist`(슈퍼 아머) 적용 권장.** 일반 타격의 경직·밀림·피격 몽타주로 보스 공격이 무한 차단되는 것을 막되, 히트 스톱은 유지되어 타격감을 살린다. 벼락 룬의 `Status.Stun`은 `ActionBlockedTags`로 별도 동작하므로 3타 기절 빌드의 가치는 그대로 보존된다. |
| `EnemyData` | `DT_Dungeon_OldMine_EnemyData` / `GiantSpider` | `MaxHealth = 600`(유효 체력 666.7), `AttackPower = 18`, `DamageReduction = 0.1`, `MoveSpeed = 320`(플레이어 500보다 느려 카이팅 가능, 거미집 감속 플레이어 300보다 살짝 빨라 장판 위협 유지) |
| `DropTable` | `DT_Enemy_GiantSpider_Drop` | `GiantSpiderDrop.csv` 가져오기 |

---

### 표 2. 보스 공격 패턴 3종 (모든 GA `bApplyEnemyDataAttack = false`)

> `EnemyData.csv`의 `AttackRange = 900`과 최장 패턴 `PatternMaxRange = 900`을 일치시켜 `0~900 cm` 전 구간에 사각지대(패턴 선택 불가 구간)가 없도록 설계했다.

#### 2-1. 공격 GA 3종 수치

| 프로퍼티 | 근접 (`GA_Enemy_GiantSpider_Melee`, `UEnemyMeleeGA`) | 돌진 (`GA_Enemy_GiantSpider_Charge`, `UEnemyChargeGA`) | 거미집 (`GA_Enemy_GiantSpider_Web`, `UEnemyHazardGA`) | 근거 |
| :--- | :---: | :---: | :---: | :--- |
| `bApplyEnemyDataAttack` | `false` | `false` | `false` | 행 하나에 공격 수치가 한 벌뿐이므로 GA BP 기본값 사용 |
| `DamageMultiplier` | `1.0` (18 dmg) | `1.35` (24.3 dmg) | `0` (미사용) | 근접은 맨몸 5~6방(판금 9~14방), 돌진은 고위협 4방(판금 7~10방), 거미집은 순수 감속·구역 통제 |
| `WindupTime` | `0.55` | `0.85` | `0.75` | 경로 표시 확인 후 회피(`DodgeDuration 0.25s`, `Cooldown 0.8s`)로 안정 대응 가능한 선딜 |
| `RecoveryTime` | `0.75` | `1.10` | `0.85` | 근접 후 1~2타 반격, 돌진 회피 후 3연타 풀 콤보 딜타임 보장 |
| `Cooldown` | `2.0` | `4.5` | `7.0` | 근접 주력 + 돌진 간헐 위협 + 거미집 남발 방지 |
| `PatternWeight` | `3.0` | `2.0` | `1.5` | 근거리(`0~260`)는 근접 우선, 중·원거리(`260~900`)는 돌진 57% : 거미집 43% |
| `PatternMinRange` | `0` | `220` | `180` | 초근접에서 어색한 돌진·장판 방지 (`220~260` 구간은 3패턴 중첩으로 변화 부여) |
| `PatternMaxRange` | `260` | `900` | `900` | `AttackRange(900)`와 일치해 사각지대 제거 |
| **패턴 고유 수치** | `HitForwardOffset`: `60`<br>`HitRange`: `180`<br>`HitRadius`: `90` | `ChargeDistance`: `850`<br>`ChargeDuration`: `0.50`<br>`ChargeOvershoot`: `180` | `HazardCount`: `3`<br>`HazardScatterRadius`: `280`<br>`CastRange`: `850`<br>`MaxActiveHazards`: `6` | 근접: 대형 보스 체격에 맞춘 전방 240+90cm 스윕<br>돌진: 속도 `1700 cm/s`(벌레 `1500`보다 빠름), `bLimitChargeToTarget=true`로 회피 시 180cm 지나침<br>거미집: 1회 3장판 군집, 최대 6개(2회분, 방 면적의 최대 ~24%)로 공간 압박하되 이동 불가 방지 |

#### 2-2. 거미집 장판 BP (`BP_Enemy_GiantSpider_Web`, `AEnemyHazardAct`) & 감속 GE

| 대상 / 프로퍼티 | 제안 값 | 근거 |
| :--- | :---: | :--- |
| `BP_Enemy_GiantSpider_Web.Radius` | `180` cm | 지름 360cm. 플레이어 회피 거리(400cm) 한 번으로 중앙에서도 깔끔하게 탈출 가능 |
| `BP_Enemy_GiantSpider_Web.LifeSpan` | `10.0` s | 다음 돌진·근접 사이클 1~2회와 겹칠 만큼 유지된 뒤 자연 소멸 |
| `BP_Enemy_GiantSpider_Web.PulseInterval` | `0.5` s | 장판 진입 시 즉각 감속 적용 및 유지 |
| `GA_Enemy_GiantSpider_Web.TargetEffects` | `GE_Enemy_WebSpider_Slow` (`SetByCaller.Duration` = `0.75` s) | `PulseInterval(0.5s)`보다 `0.25s` 길게 두어 밟고 있는 동안 끊김 없이 감속(`WebSpider.SlowRatio = 0.6`, 이속 `500 → 300`)이 유지되고, 벗어나면 0.25~0.75초 안에 곧바로 해제됨 |

---

### 표 3. 의뢰·아이템 (`DA_Quest_OldMine` · `DA_Item_RecipeBook_Spear_Common` · `DA_Item_GiantSpiderFang`)

| 대상 / 프로퍼티 | 제안 값 | 근거 |
| :--- | :--- | :--- |
| `DA_Quest_OldMine.DisplayName` | `옛 광산 · 갱도 조사 및 거대 거미 토벌` | README 7.3 의뢰 1 제목 일치 |
| `DA_Quest_OldMine.Description` | `옛 광산 2층의 경계석을 조사해 지도에 기록하고, 최하층의 광산 거대 거미를 처치한 뒤 무사히 귀환하십시오.` | 출정 게시판 의뢰 설명 |
| `DA_Quest_OldMine.RewardGold` | `200` (200G) | 1회 한정 의뢰 완료금. 일반 창 제작비(200G)를 바로 충당할 수 있으며 지도 판매가(~220G)와 동급 수준이라 경제를 깨지 않음(아래 검토 참고) |
| `DA_Quest_OldMine.RewardItems` | `Item:DA_Item_RecipeBook_Spear_Common` × 1 | 창고 입고 시 `Recipe:DA_Recipe_Spear_Common` 자동 해금 |
| `DA_Quest_OldMine.CompletionTitle` | `옛 광산 의뢰 완료 (MVP)` | 완료 화면 제목 (`UQuestCompleteWdgt`) |
| `DA_Quest_OldMine.CompletionMessage` | `경계석 기록과 광산 거대 거미 토벌을 무사히 마쳤습니다!`<br>`길드 보수로 창 제작서(일반)와 의뢰 완료금이 지급되었습니다.`<br><br>`대장간에서 새 무기를 단조하거나, 보스에게서 얻은 희귀 제작서로 더 강한 장비를 만들어 옛 광산에 다시 도전해 보세요.` | MVP 달성 안내 + 창 제작·희귀 제작서 재도전 동기 연결 |
| `DA_Item_RecipeBook_Spear_Common` | `Category = Recipe`, `DisplayName = "일반 창 제작서"`, `MaxStack = 1`, `BuyPrice = 0`, `SellPrice = 30`, `UnlockRecipes = [Recipe:DA_Recipe_Spear_Common]` | 희귀 제작서 판매가(60G)의 50% (T029 각주와 일치). 이미 해금된 뒤 남을 때만 30G에 판매 |
| `DA_Item_GiantSpiderFang` | `Category = Byproduct`, `DisplayName = "거대 거미 독니"`, `Description = "광산 거대 거미에게서 얻은 크고 날카로운 독니. 상점에 높은 값으로 팔 수 있다."`, `MaxStack = 5`, `MaxPerExpedition = 0`, `BuyPrice = 0`, `SellPrice = 80` | 일반 최고가 부산물(`OreShell` 18G)의 약 4.4배, 중복 희귀 제작서(60G)보다 높아 안전 주머니 보호 가치가 분명하면서도 지도 1장(~220G)보다 낮아 인플레이션 방지 |

---

### 근거와 검토

#### 1. 보스 드롭 기대값 (`GiantSpiderDrop.csv`)
- 구성: `GiantSpiderFang` 확정 1개 (`Chance = 1`) + 희귀 제작서 4종 각각 독립 `Chance = 0.35` (`MinCount = 1`, `MaxCount = 1`).
- **처치 1회당 희귀 제작서 기대 수:** $4 \times 0.35 = \mathbf{1.40\text{장}}$.
- **최소 1장 이상 획득 확률:** $1 - (1 - 0.35)^4 = \mathbf{82.15\%}$ (0장 확률 17.85%로 좌절감 최소화, 0장이어도 `거대 거미 독니` 80G 확정 획득).
- **희귀 제작서 4종 전부 수집 기대 처치 횟수:** 독립 베르누이 4종 포함-배제 공식
  $$E[N] = \frac{4}{0.35} - \frac{6}{1-0.65^2} + \frac{4}{1-0.65^3} - \frac{1}{1-0.65^4} \approx \mathbf{5.34\text{회}}$$
  - 3주 MVP 전체 플레이 분량(약 30~40분, 탐사 5~8회) 안에서 명당 지도를 보관해 재출정하며 희귀 제작서 4종을 현실적으로 모을 수 있는 횟수다.

#### 2. 보스전 난이도·소요 시간 검토 (목표: 1~2분, 일반 무기 통과 가능)
- **보스 유효 체력:** $600 / (1 - 0.1) = \mathbf{666.7}$.
- **플레이어 공격력 기준 (`AttackPower = 10`, 망치 3연타 `1.0 / 1.0 / 1.6 = 36` dmg):**
  - **일반 망치(노룬·기본 공격+회피만):** 패턴 회피 후 반격 기준 실효 DPS 약 `7.2` → 처치 시간 **약 93초 (1분 33초)**. README 3장 "기본 공격과 회피만으로 모든 필수 전투 통과" 충족.
  - **일반 망치(2소켓: 파쇄 1 + 임시 룬 1):** 3타 강화·추가 효과 포함 실효 DPS 약 `9.5` → 처치 시간 **약 70초 (1분 10초)**.
  - **희귀 무기(4소켓, 3중첩 공명):** 실효 DPS 약 `14~16` → 처치 시간 **약 42~48초**.
- **생존력 비교 (근접 `18` / 돌진 `24.3` 기준):**
  - **맨몸(HP 100):** 근접 5.6방 / 돌진 4.1방 (회복 물약 1개당 35 HP 회복 → 실수 2~3회 허용).
  - **일반 판금(HP 150, 피감 10%):** 근접 `16.2` dmg(9.3방) / 돌진 `21.9` dmg(6.9방), 물약 52.5 HP 회복 → 안정적 클리어.
  - **희귀 판금(HP 200, 피감 20%, 경직 저항):** 근접 `14.4` dmg(13.9방) / 돌진 `19.4` dmg(10.3방), 물약 70 HP 회복 → 확실히 수월해져 장비 성장 체감이 분명함.

#### 3. 경제 검토 (지도 판매가·제작비·상점 해금 비교)
- **기준선 (T029):** 일반 파밍 1회 순수익 약 `250~290G`(지도 ~220G + 부산물 ~110G − 소비템 ~60G). 상점 진열 해금 누적 지출 `120G`(룬 원석·조명탄) / `300G`(긴급 귀환 부적). 제작비: 일반 창 `200G`, 일반 방어구 `160~185G`, 희귀 방어구 `420~455G`, 희귀 무기 `525G`.
- **의뢰 완료금 `200G` (1회 한정):**
  - 첫 클리어 정산 시 지도 판매가(`~220G + 200G = ~420G`) + 독니(`80G`) + 일반 부산물(`~100G`) ≈ 총 `600G` 확보.
  - 바로 해금된 **일반 창(200G)**을 제작하고 소비템·재료를 사면 상점 2단계(`300G`, 긴급 귀환 부적)에 자연스럽게 도달한다. 희귀 장비(`420~525G`)는 1벌을 바로 만들거나 재료 1판 추가 파밍이 필요한 선이라 초반 성장 단계를 건너뛰지 않는다.
  - 1회 한정 보상이며 지도 판매 시에만 지급되므로 반복 파밍·무한 골드 악용 불가.
- **보스 반복 처치 수익 (4종 해금 후 기준):**
  - 독니 `80G` + 중복 희귀 제작서 평균 `1.4 × 60G = 84G` = 보스 추가 수익 평균 **~164G / 출정**.
  - 3층 완주(5~8분, 소비템 지출 증가 ~100G) 기준 총 순수익 약 `390G` → 희귀 장비 1벌(`420~525G`) 제작·복구(사망 30% 소실 대비)에 약 1.1~1.4회 보스 클리어가 필요해 리스크·리턴 균형이 적절하다.

---

### 남은 문제
- `README.md:173`의 1번 의뢰 보상 문구에 "창 제작서(일반), 가죽/판금 일반 제작서"가 남아 있으나(T029 기보고), 실제 구조(T035·T029)에서는 일반 가죽/판금이 시작 해금(`bUnlockedByDefault = true`)이고 의뢰 보상은 창 제작서(일반) 1종이다. 문서 동기화는 별도 정리 시 반영하면 된다.
- 보스전 소요 시간(목표 1~2분)과 거미집 `Radius`/`MaxActiveHazards` 체감은 실제 `BP_EnemyGiantSpiderChar` 캡슐 크기·애니메이션 길이에 따라 플레이테스트(테스트 018)에서 소폭 보정할 수 있다.
