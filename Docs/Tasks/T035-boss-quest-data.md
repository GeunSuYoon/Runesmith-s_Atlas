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
- [ ] CSV 형식이 기존 테이블 구조와 맞는다(열 이름·순서, 아이템 ID 형식 `Item:DA_Item_...`)
- [ ] 표 1~3을 모두 채우고 값마다 근거를 적었다
- [ ] 경제·난이도 검토 결과를 적었다

## 에디터에서 해야 할 일
- (Claude가 통합 때) 위 "데이터" 항목

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 표 1·2·3:
- 근거와 검토:
- 남은 문제:
