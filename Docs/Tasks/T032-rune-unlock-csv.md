# T032 룬 제작법 해금률 CSV
- 마일스톤: M2-6 (M2-G)
- 담당: Gemini
- 브랜치: feat-m2-6-rune-unlock-csv
- 먼저 읽을 것: README.md 5장(룬 해금), 6.3, 7.3(1번 의뢰 보상), Docs/Rules/Architecture.md "귀환·구출 정산과 저장 (M2-6)"·"DataTable 원본은 CSV", `RA/Source/RA/Public/Data/RuneUnlockRow.h`

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Data/RuneUnlockRow.h` — `FRuneUnlockRow`(`ProgressPerReturn` 0~1). 행 이름 = 룬 에셋 이름

## 할 일
1. `RA/Content/RA/Data/Rune/Unlock.csv`를 만든다. 열: `---,ProgressPerReturn`. 행: `DA_Rune_Break`, `DA_Rune_Guard`, `DA_Rune_Fire`, `DA_Rune_Gust`, `DA_Rune_Lightning`, `DA_Rune_Vampire`.
2. 증가량을 정한다. 규칙(2026-12-02 사용자 결정): 무사 귀환 순간 임시 소켓에 끼고 있던 룬 **하나마다** `ProgressPerReturn`을 더하고(같은 룬 2개면 두 번), 누적이 1(100%)이 되면 영구 해금. 사망하면 쌓이지 않는다.
   - 기준: 탐사 1회 5~8분, 일반 무기 임시 소켓 1칸·희귀 2칸(`Data/Equipment/Grade.csv`), 옛 광산 룬 성소 수(`Data/01_OldMine/Discovery.csv`·`GridPreset.csv`), 3중첩을 노리면 같은 룬을 여러 개 낀다.
   - `DA_Rune_Break`는 시작부터 해금이라 값이 쓰이지 않는다(0 또는 아무 값, 이유를 적는다).
   - 의뢰 보상 전용으로 남길 룬이 있으면 0으로 두고 이유를 적는다.
3. 줄바꿈 CRLF. 숫자 형식은 기존 CSV(`Data/Rune/Stack.csv`)와 같게.

## 수정 가능한 파일
- `RA/Content/RA/Data/Rune/Unlock.csv` (새 파일)

## 데이터
- 테이블 에셋 `DT_Rune_Unlock`(`/Game/RA/Rune/`)은 Claude가 통합 때 이 CSV로 가져오고 `UTownDS::RuneUnlockTable`에 지정한다.

## 완료 기준
- [ ] CSV 6행, 행 이름이 룬 에셋 이름과 정확히 같다
- [ ] 값마다 근거(몇 번 귀환하면 해금되는지)를 완료 보고에 적었다
- [ ] 지나치게 빠른 해금 경로가 없는지 검토했다

## 에디터에서 해야 할 일
- (Claude가 통합 때) `DT_Rune_Unlock` 가져오기, `UTownDS::RuneUnlockTable` 지정

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 값과 근거: (룬별 증가량, 예상 귀환 횟수)
- Architecture.md에 반영할 내용:
- 남은 문제:
