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
- [ ] 1~2번 표(현재 수치·경제 시뮬레이션) 작성
- [ ] 3번 CSV 수정과 변경 목록(이전 → 새 값, 이유)
- [ ] 4번 에셋 수치 제안 표
- [ ] 5번 보스 패턴 수치(목표 시간·CSV 변경·GA 제안 표)
- [ ] CSV 열 구조가 그대로고 CRLF 유지
- [ ] 테스트 없음: 데이터 수치만 바꾼 작업 (확인은 Claude 통합 후 사용자 플레이테스트)

## 에디터에서 해야 할 일
- (Claude가 통합 때) 바뀐 CSV에 대응하는 DataTable·CurveTable을 Reimport하고 저장, 4번 표 값을 DA·BP에 넣는다

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 1. 현재 수치 표:
- 2. 경제 시뮬레이션:
- 3. CSV 변경 목록:
- 4. 에셋 수치 제안:
- 5. 보스 패턴:
- 남은 문제:
