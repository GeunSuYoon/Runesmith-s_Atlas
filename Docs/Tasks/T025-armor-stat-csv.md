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
- [ ] CSV 열·행 형식이 기존 `Content/RA/Data/Rune/Stack.csv`와 같다
- [ ] README 4.2 범위를 벗어나지 않거나, 벗어나면 이유를 보고한다

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 등급별 정수 값 표:
- 밸런스 의견:
