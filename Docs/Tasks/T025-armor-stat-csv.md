# T025 방어구 등급별 수치 CSV 초안
- 마일스톤: M2-2 (M2-G 데이터)
- 담당: Gemini
- 브랜치: data-armor-stat (기준: `feat-weapon-socket`)
- 먼저 읽을 것: README.md 4.2·6.3, Docs/Rules/Architecture.md "장비 인스턴스와 룬 소켓 (M2-2)" 결정, `RA/Source/RA/Public/Data/ArmorDefinitionDA.h`(`FArmorGradeEffect`), `RA/Content/RA/Data/Equipment/Grade.csv`(등급 5단계, Claude 작성)

## 구조 (Claude가 미리 만든 파일)
- `FArmorGradeEffect`: 등급마다 지속 GE 목록 + 루스 태그 + 배낭·안전 주머니 추가 칸(정수). GE의 수치는 CurveTable `CT_Armor_Stat`에서 읽는다(Claude가 GE 에셋을 만든다).

## 할 일
1. `RA/Content/RA/Data/Armor/Stat.csv`(CurveTable, 보간 Constant) 초안. 행 = `<계열>.<수치>`, 열 = 등급 번호 1~5(1 = Common … 5 = Legendary). 행 예:
   - `Leather.MoveSpeedRatio` (이동 속도 곱, README: +10~20% → 1.10~1.20)
   - `Leather.DodgeCooldownRatio` (회피 쿨다운 곱, 1 미만)
   - `Plate.MaxHealthBonus` (최대 체력 더하기, README: +50~160)
   - `Plate.DamageReduction` (받는 피해 감소 더하기, README: 0.10~0.30)
   - 확장 등급(고급·영웅)은 앞뒤 등급 사이 값.
2. 등급별 정수 값(배낭 +2/+4, 전설 안전 주머니 +1, 판금 희귀 이상 경직 저항, 판금 전설 보스전 보호막)을 표로 정리해 완료 보고에 적는다(Claude가 DA에 넣는다).
3. 플레이어 기본 능력치(`Content/RA/Data/Player/` 또는 `DT_Player_InitStats` 원본)와 적 공격력(`Content/RA/Data/01_OldMine/EnemyData.csv`)을 기준으로, 판금 피해 감소가 수호 룬·피격 무적과 겹쳐 무적에 가깝게 되지 않는지 확인해 의견을 적는다.

## 수정 가능한 파일
- `RA/Content/RA/Data/Armor/Stat.csv` (새 파일, CRLF)
- 이 요청서의 완료 보고

## 완료 기준
- [x] CSV 열·행 형식이 기존 `Content/RA/Data/Rune/Stack.csv`와 같다
- [x] README 4.2 범위를 벗어나지 않거나, 벗어나면 이유를 보고한다

## 완료 보고 (수행자가 작성)
- 변경한 파일:
  - `RA/Content/RA/Data/Armor/Stat.csv` (신규 생성, CurveTable Constant 보간용, CRLF)
  - `Docs/Tasks/T025-armor-stat-csv.md` (완료 기준 체크 및 완료 보고 작성)
- 테스트 없음: 데이터 CSV 초안 작성 작업으로 코드·에셋 변경이 없음.
- `Stat.csv` 수치 근거 (열 `1`=Common ~ `5`=Legendary):
  - `Leather.MoveSpeedRatio`: `1.1 / 1.125 / 1.15 / 1.175 / 1.2` — README 4.2(+10~20%) 기준 균등 분할. 기본 이동 속도 500 기준 550~600 cm/s.
  - `Leather.DodgeCooldownRatio`: `0.9 / 0.85 / 0.8 / 0.75 / 0.7` — `GA_Player_Dodge` 기본 쿨다운 0.8초·무적 0.25초 기준(피격 가능 틈 0.55초). 전설(0.7)에서도 쿨다운 0.56초(틈 0.31초)를 남겨 연속 회피 무적 남용을 방지.
  - `Plate.MaxHealthBonus`: `50 / 75 / 100 / 130 / 160` — README 4.2(+50~160) 기준. 기본 체력 100 대비 총 150~260.
  - `Plate.DamageReduction`: `0.1 / 0.15 / 0.2 / 0.25 / 0.3` — README 4.2(-10~30%) 기준 5%p 균등 증가.
  - `Plate.BossShieldRatio`: `0 / 0 / 0 / 0 / 0.25` — README 4.2(판금 전설 보스전 시작 보호막). 전설 최대 체력 260 기준 보호막 65(피해 감소 30% 반영 시 실질 흡수량 약 92.9).
  - 참고: README 4.2의 가죽 `표식/함정 탐지 반경 증가`는 현재 탐지 반경 시스템 미구현 상태라 이번 CSV에서 제외했다.
- 등급별 정수 값 표 (`UArmorDefinitionDA::GradeEffects` 입력용):

| 계열 | 등급 | `BackpackSlotBonus` | `SafePouchSlotBonus` | `GrantedTags` | 비고 |
| :--- | :--- | :---: | :---: | :--- | :--- |
| **가죽 (Leather)** | Common (1) | 2 | 0 | (없음) | 총 배낭 8칸 + 안전 주머니 1칸 |
| **가죽 (Leather)** | Uncommon (2) | 3 | 0 | (없음) | 확장 등급(일반·희귀 중간값), 총 배낭 9칸 |
| **가죽 (Leather)** | Rare (3) | 4 | 0 | (없음) | 총 배낭 10칸 + 안전 주머니 1칸 |
| **가죽 (Leather)** | Epic (4) | 4 | 0 | (없음) | README 상한(+4칸) 유지, 이속·회피 쿨감으로 차별화 |
| **가죽 (Leather)** | Legendary (5) | 4 | 1 | (없음) | 총 배낭 10칸 + **안전 주머니 2칸** |
| **판금 (Plate)** | Common (1) | 0 | 0 | (없음) | — |
| **판금 (Plate)** | Uncommon (2) | 0 | 0 | (없음) | — |
| **판금 (Plate)** | Rare (3) | 0 | 0 | `State.StaggerResist` | README "희귀 이상 공격 중 경직 저항" |
| **판금 (Plate)** | Epic (4) | 0 | 0 | `State.StaggerResist` | — |
| **판금 (Plate)** | Legendary (5) | 0 | 0 | `State.StaggerResist` | 보스전 시작 보호막(`Plate.BossShieldRatio` = 0.25, M3-1 연동) |

- 밸런스 의견 (플레이어 기본치 + 옛 광산 적 + 수호 룬 + 피격 무적 교차 검토):
  1. **피해 감소 자체의 상한 안전성:** 현재 플레이어 측 `DamageReduction` 공급원은 판금 방어구가 유일하며 `UStatDamageEC`에서 `[0, 1]` 클램프 후 곱연산(`× (1 - DR)`)한다. 따라서 최대 30%(전설)로 고정되어 피해 감소 합산으로 무적에 가까워지는 경로는 없다.
  2. **체력·피해 감소·비율 보호막/회복의 3중 시너지:** 기준값(`DT_Player_InitStats` 체력 100, 옛 광산 적 공격력 `8~12` 평균 10, `HitReactComp.InvincibleDuration` 0.8초)에서 판금의 유효 체력(EHP = `MaxHP / (1 - DR)`)은 일반 `166.7`(1.67배, 16.7대) → 희귀 `250.0`(2.50배, 25.0대) → 전설 `371.4`(3.71배, 37.1대)로 상승한다. 여기에 최대 체력 비례 효과인 **수호 룬**(방 진입 시 `MaxHealth × 0.10`, 3중첩 시 8초 비피격 후 1회 재생성), **회복 물약**(`MaxHealth × 0.35`), **흡혈 룬**(처치 `8~14%`)이 겹치면 효과가 `1 / (1 - DR)`만큼 증폭된다.
     - 예: **판금 희귀(MVP 최고 등급) + 수호 3중첩**이면 방마다 보호막 `20`(실질 피해 흡수 `25`, 옛 광산 적 2.5대), 1회 재생성 포함 `50`(5대)을 체력 손실 없이 막는다.
     - 여기에 피격 무적 `0.8초`가 보호막 흡수 피격에도 발동(`UStatAttrSet`이 최종 피해 > 0일 때 `Event.Stat.Damaged` 전송)하므로, 적 3~4마리에게 둘러싸여도 0.8초당 1대만 맞아 **옛 광산 일반 방(공격력 8~12)에서는 판금 희귀 + 수호 조합이 사실상 체력 손실 없이 통과 가능할 정도로 매우 단단하다.**
  3. **조정 권고:**
     - 단, 판금 희귀는 MVP 중반 이후 제작·드롭 장비이며 사망 소실 확률 30%를 감수하는 보상이므로, 우선 README 범위(`+50~160`, `0.10~0.30`)를 유지하는 것이 타당하다.
     - 대신 **M3-1 보스(광산 거대 거미)** 공격력을 일반 적 대비 뚜렷하게 높이고(예: 18~25), M3-3 밸런스 패스에서 판금이 지나치게 안전하다고 체감되면 방어구 수치보다 먼저 **`BP_PlayerChar`의 `HitReactComp.InvincibleDuration`을 0.8초 → 0.5~0.6초**로 줄이는 편이 다수 적 포위 리스크를 살리는 데 효과적이다.
  4. **구조 연동 시 참고 사항 (Claude 확인용):**
     - **수호 룬 ↔ 판금 전설 보스 보호막 덮어쓰기 주의:** `GE_Rune_Guard_Shield`가 `Shield`를 **Override**(`MaxHealth × 0.10`)로 설정하므로, M3-1에서 보스전 시작 보호막(`0.25`)을 구현할 때 수호 룬의 `RoomEnter`가 나중에 실행되면 25% 보호막이 10%로 덮어써질 수 있다. 보스 보호막을 `Additive`로 주거나 더 큰 값 유지 처리가 필요하다.
     - **회피 쿨다운 배율 연결:** 현재 `UStatAttrSet`에 회피 쿨다운 배율 속성이 없고 `UDodgeGA::ApplyCooldown`이 `CooldownDuration`을 직접 넘기고 있어, `Leather.DodgeCooldownRatio`를 반영할 속성 또는 `UDodgeGA` 연동이 필요하다.
     - **플레이어 `State.StaggerResist` 실효성:** 현재 `BP_PlayerChar`의 `HitReactComp`는 `StaggerDuration = 0`, `PushDistance = 0`, `HitMontage = 없음`(T017)이라, 플레이어 경직·밀림이 0인 상태에서는 판금 희귀 이상의 `State.StaggerResist`가 체감되지 않는다. 보스 강공격 등에 경직/밀림을 넣거나 플레이어 기본 피격 반응을 조정할 때 함께 검토할 필요가 있다.


## 통합 검토 (Claude, 2026-11-30)
- 수정 범위: CSV·요청서만. 형식은 `Rune/Stack.csv`와 같다(CRLF).
- 반영: `CT_Armor_Stat`으로 가져와 가죽·판금 GE가 읽는다(GE 레벨 = 등급 번호). 정수 값 표대로 `DA_Armor_Leather`·`DA_Armor_Plate`의 등급별 칸 보너스·경직 저항 태그를 넣었다.
- 보류: `Leather.DodgeCooldownRatio`(회피 쿨다운 배율 속성 없음), `Plate.BossShieldRatio`(M3-1). 무적 시간 0.8초 조정 의견은 M3-3 밸런스 때 본다.
