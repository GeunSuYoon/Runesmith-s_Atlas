# T040 전체 코드·문서 정합성 리뷰
- 마일스톤: M3-G
- 담당: Gemini
- 브랜치: docs-m3-g-review (`feat-m3-3-freeze`에서 갈라 시작한다)
- 먼저 읽을 것: README.md 전체, AGENTS.md, Docs/Rules/GenerateRules.md, Docs/Rules/Architecture.md, Docs/Milestones.md

## 구조 (Claude가 미리 만든 파일)
- 없음. 코드·문서는 고치지 않고 이 파일의 완료 보고에 결과만 적는다.

## 할 일
콘텐츠 동결(12-10) 전 마지막 대조. 어긋난 지점을 찾아 **목록으로만** 보고한다(임의로 맞추지 않는다, AGENTS.md 1장).

1. **README ↔ 구현:** README 3~8장의 규칙·수치가 Architecture.md 결정과 실제 코드(`RA/Source/RA`)·CSV(`RA/Content/RA/Data`)와 맞는지. 이미 사용자 결정으로 바뀐 것(예: 전투 보상 3지선다 끔, 부산물 자동 판매 없음, 의뢰 완료금 귀환 즉시 지급)은 README에 반영됐는지도 본다.
2. **Architecture.md ↔ 코드:** "클래스 구조"의 상속 트리·"클래스별 역할" 표에 있는 클래스·함수·프로퍼티가 헤더에 실제로 있는지, 헤더에 있는데 문서에 없는 클래스가 있는지. "블루프린트 연결 현황" 표에 같은 행이 두 번 들어간 곳(중복 행)도 적는다.
3. **명명 규칙:** 클래스·파일 이름이 GenerateRules.md 2·3장(접미사 약어 표), CSV 폴더·이름이 1.3을 따르는지. Public/Private 경로 짝이 맞는지.
4. **하드코딩:** 코드에 던전·무기·룬·적 이름이나 정량 수치(피해·시간·거리·확률·가격)가 `UPROPERTY` 노출 없이 박힌 곳(AGENTS.md 3장). 생성자 초깃값으로만 쓰이고 `EditDefaultsOnly` 등으로 노출된 것은 문제가 아니다.
5. **Milestones.md:** 각 행의 상태가 git 기록(`git log --oneline`)과 맞는지, 남은 "대기" 항목.
6. **알려진 제한:** Architecture.md "알려진 제한" 중 이미 해결된 것, 해결 안 됐는데 빠진 것.

## 수정 가능한 파일
- `Docs/Tasks/T040-consistency-review.md` (완료 보고 칸만)

## 데이터
- 없음

## 완료 기준
- [x] 1~6 항목마다 "문제 없음" 또는 어긋난 지점 목록(파일:줄, 무엇이 다른지, 어느 쪽을 기준으로 맞추면 될지 제안)
- [x] 심각도 표시: 동결 전에 고쳐야 함 / 문서만 고치면 됨 / 나중
- [x] 테스트 없음: 리뷰 작업

## 에디터에서 해야 할 일
- 없음 (에디터 MCP를 쓸 수 있으면 블루프린트 연결 현황 표의 에셋이 실제로 있는지 조회해도 된다. 변경은 하지 않는다)

## 완료 보고 (수행자가 작성)
- 테스트 없음: 리뷰 작업 (코드·에셋 변경 없음)

### 1. README ↔ 구현
- **사용자 결정 반영 확인(정상):** 전투 보상 3지선다 제외(`README.md:34`), 부산물 자동 판매 없음(`README.md:37, 118~120, 138`), 의뢰 완료금 귀환 즉시 지급·의뢰 1-1/1-2 분리(`README.md:173~178`), 저장 슬롯 1개·거점 변경마다 자동 저장(`README.md:180`)은 README에 반영되어 있다.
- **어긋난 지점:**
  - `README.md:72` — 가죽 방어구 효과에 "회피 쿨감, 표식/함정 탐지 반경 증가"가 적혀 있으나, `Leather.DodgeCooldownRatio`는 `RA/Content/RA/Data/Armor/Stat.csv`에만 있고 `UDodgeGA`에 미연결이며, "표식/함정 탐지 반경 증가"는 코드·데이터 모두 미구현. → **제안:** MVP 범위에 맞춰 README에 미구현/추가 목표 표기 또는 회피 쿨감 연결 여부 확정 (`[나중]` / `[문서만 고치면 됨]`)
  - `README.md:73` — 판금 방어구에 "희귀 이상 공격 중 경직 저항", "전설 착용 시 보스전 시작 보호막"이 적혀 있으나, 구현은 `State.StaggerResist` 상시 부여(공격 중에 한정되지 않음)이고 `Plate.BossShieldRatio`(0.25)는 전설 등급이 MVP 밖이라 미연결(`Architecture.md:281`). → **제안:** 구현 기준으로 README 문구 수정 (`[문서만 고치면 됨]`)
  - `README.md:75, 78~80, 111` — 소비 아이템별 퀵슬롯 번호(`1`·`2`·`3`)가 고정되고 "퀵슬롯에 올라가지 않은 소비 아이템만 `[사용]` 버튼 표시"로 적혀 있으나, 2026-11-30 결정으로 인벤토리에 독립 `QuickSlot` 구역(3칸)이 생겨 플레이어가 자유 배치하며, 쓸 수 있는 소모품이면 어느 칸에서든 `[사용]` 버튼이 보인다(`Architecture.md:224~225, 700`). → **제안:** 구현 기준으로 README 4.3·6.1 갱신 (`[문서만 고치면 됨]`)
  - `README.md:78` — 회복 물약에 "등급에 따른 회복량 및 스택 차등"이 적혀 있으나, 실제 구현은 단일 아이템(`DA_Item_HealPotion`, `HealPotion.HealRatio=0.35`, `Data/Item/Stat.csv`)뿐이다. → **제안:** 구현 기준으로 README 갱신 (`[문서만 고치면 됨]`)
  - `README.md:79` — 탐지 조명탄이 "시야를 넓히고 인접 방의 표식·함정 위치를 지도에 즉시 표시"라 적혀 있으나, 구현(`UItemFlareGA`)은 주변 칸 지형을 지도에 흐리게 표시(`UDungeonSubsys::RevealCells`)할 뿐 시야 확장·표식/함정 표시는 없다. → **제안:** 구현 기준으로 README 4.3 갱신 (`[문서만 고치면 됨]`)
  - `README.md:106` — "거점에서는 이동과 상호작용만 한다(추후 연습장에서 전투 실험 예정)"로 적혀 있으나, M3-2에서 거점 훈련장(`ATrainingZoneVol`)·허수아비(`ATrainingDummyChar`)·튜토리얼·거점 Tab 간이 지도가 이미 구현되었다. → **제안:** 구현 기준으로 README 6.1 갱신 (`[문서만 고치면 됨]`)
  - `README.md:112` — 배낭 가득 찼을 때 교체 팝업 설명이 "버리고 교체"로 되어 있으나, 2026-11-30 결정으로 교체된 기존 아이템은 파기하지 않고 드롭 자리에 떨어뜨린다(`UInventoryComp::ReplaceWithDrop`, `Architecture.md:226`). → **제안:** 구현 기준으로 README 6.1 갱신 (`[문서만 고치면 됨]`)
  - `README.md:147~149` ↔ `Docs/Rules/Architecture.md:529` — 광산 일반 적 부산물 3종의 한글 표기가 어긋난다(벌레 갑각 ↔ 벌레 껍질, 원석 껍질 ↔ 광석 껍데기, 박쥐 이빨 ↔ 박쥐 송곳니). → **제안:** 실제 `DA_Item_*` 에셋의 `DisplayName` 기준으로 문서 통일 (`[문서만 고치면 됨]`)
  - `README.md:152` — 광산 거대 거미 패턴에 "근접 공격·직선 돌진·거미집 생성"만 적혀 있고, M3-1/M3-2에서 추가된 체력 절반 이하 거미 소환(`GA_Enemy_GiantSpider_Summon`)과 체력 절반 시퀀서 연출이 빠져 있다. → **제안:** 구현 기준으로 README 7.1.1 갱신 (`[문서만 고치면 됨]`)
  - `README.md:163` — "귀환 지점은 1층 입구다"만 적혀 있고, M3-1에서 추가된 보스 처치 후 보스방 귀환 지점 생성(`bReturnPointAfterBoss`)이 빠져 있다. → **제안:** 구현 기준으로 README 7.2 갱신 (`[문서만 고치면 됨]`)
  - `README.md:193` — "`FWeaponInstance`에 `Rarity`와 `MaxRuneSlots`를 저장"이라 적혀 있으나, 실제 `RA/Source/RA/Public/Data/EquipmentData.h:52~72`는 `Grade`(`EEquipmentGrade`)를 저장하고 소켓 수는 `DT_Equipment_Grade`(`FEquipmentGradeRow::MaxSockets`)에서 조회한다. → **제안:** 코드 기준으로 README 8.1 갱신 (`[문서만 고치면 됨]`)

### 2. Architecture.md ↔ 코드
- **블루프린트 연결 현황 중복 행:**
  - `Docs/Rules/Architecture.md:608~616`과 `617~625` — 거점 경제(M2-3) 에셋 9행(`DA_Item_*`, `DA_Recipe_*`, `DA_Shop_Town`, `BP_TownFacilityAct_*`, `PC_Player_Town`, `GM_Town · Lvl_Town`, `WBP_Town_HUD ...`, `WBP_Town_ItemEntry ...`, `016_TownEconomy/*`)이 완전히 동일하게 두 번 들어가 있다. → **제안:** `617~625`행 삭제 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:583~584` vs `613, 650` — `GM_Town`과 `Lvl_Town`이 M1-4(폰 없음·`PC_Town`), M2-3(`BP_PlayerChar`·`PC_Player_Town`), M3-2(훈련장 추가)로 여러 행에 흩어져 있다. → **제안:** 최신 상태 기준으로 한 행에 통합 (`[문서만 고치면 됨]`)
- **블루프린트 연결 현황 오래된 내용:**
  - `Docs/Rules/Architecture.md:610(619)` — `DA_Shop_Town`에 "임시(M2-7, M3-1 보스 드롭 때 제거): 희귀 제작서 4종(0, 150G)"이 남아 있으나 `635`행대로 M3-1에서 이미 제거되었다. → **제안:** 임시 진열 문구 삭제 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:612(621)` — `PC_Player_Town`에 `bMapInputEnabled = false`로 적혀 있으나 M3-2에서 `true`(`MapWidgetClass = WBP_Town_Map`)로 바뀌었고, `ReportWidgetClass`·`QuestCompleteWidgetClass`·`SystemMenuClass`·`WBP_HUD_Tutorial` 연결도 반영이 필요하다. → **제안:** 최신 에셋 설정으로 갱신 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:524` — `PC_Player` 행에 M2-5 이후 추가된 `QuickSlotActions`, `CloseUIAction`, `QuickSlotBarClass`, `InteractPromptClass`, `ReplaceWidgetClass`, `DeathNoticeClass`, `SystemMenuClass`, `HUDWidgetClasses`(`WBP_HUD_BossBar`)가 누락되었다. → **제안:** 최신 에셋 설정으로 갱신 (`[문서만 고치면 됨]`)
- **상속 구조 트리:**
  - `RA/Source/RA/Public/Data/EnemyDataRow.h:16` — `FEnemyDataRow : FTableRowBase`가 "클래스별 역할"(`706`행)에는 있으나 상속 트리의 `FTableRowBase`(`476~482`행)에서 빠져 있다. → **제안:** 상속 트리에 추가 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:447, 458` — `UTickableWorldSubsystem` 루트가 두 번 분리되어 있다(`UDungeonSubsys`, `UCinematicSubsys`). → **제안:** 하나의 루트로 합침 (`[문서만 고치면 됨]`)
- **클래스별 역할 표:**
  - `Docs/Rules/Architecture.md:776` (`UQuestSubsys`) — 헤더(`RA/Source/RA/Public/Subsystem/QuestSubsys.h`)에 존재하지 않는 `GetQuestRewardGold`가 적혀 있다(의뢰 완료금 즉시 지급 결정으로 제거됨). → **제안:** 표에서 제거 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:126, 735` (`UExpeditionSubsys::GetQuestReward`) — "M3-1 전까지 0"이라 적혀 있으나, `269`행 결정대로 의뢰 완료금은 귀환 즉시 지급되므로 이후에도 0 유지가 맞다. → **제안:** `269`행과 맞게 문구 정리 (`[문서만 고치면 됨]`)
  - `Docs/Rules/Architecture.md:681~795` — 헤더에는 있으나 "클래스별 역할" 표에 단독 행이 없는 클래스: `ARAGM`(`Framework/RAGM.h`), `APlayerChar`(`Player/PlayerChar.h`), `UInteractPromptWdgt`(`Widget/InteractPromptWdgt.h`), `UWorldLabelWdgt`(`Widget/WorldLabelWdgt.h`), `UInventorySlotDDO`(`Widget/InventorySlotDDO.h`) (※ `UEnemyMeleeGA`·`UEnemyChargeGA`·`UEnemyProjectileGA`, `UItemEffectGA`·`UItemReturnGA`·`UItemFlareGA`는 부모 행에 묶여 설명됨). → **제안:** 필요 시 단독 행 보충 (`[문서만 고치면 됨]`)
- **GameplayTag 표 (`798~812`행):** 코드(`RAGameplayTags.cpp`) 52개와 완전 일치 — **문제 없음**.

### 3. 명명 규칙
- **클래스·접미사 (`GenerateRules.md` 2·3장):** `Public/` 전체 184개 선언(클래스·구조체·열거형) 검사 결과 접미사 약어 위반 0건, 25자 초과 클래스명 0건 — **문제 없음**.
- **에셋 접두사 (`GenerateRules.md` 4.2장):** `Content/RA/` 전체 272개 `.uasset`/`.umap` 검사 결과 접두사 위반 0건 — **문제 없음**.
- **CSV 폴더·이름 (`GenerateRules.md` 1.3장):** `Content/RA/Data/` 하위 26개 CSV 모두 `01_OldMine/` 및 `[LogicName]/`(`Armor`, `Enemy`, `Equipment`, `Item`, `Rune`, `Test`) 규칙 준수 — **문제 없음**.
- **줄바꿈(CRLF, `AGENTS.md` 3장):** `Source/RA/Public`·`Private`·`Docs` 전체 `.h`/`.cpp`/`.md` 중 LF 전용 파일 0건 — **문제 없음**.
- **Public/Private 경로 짝 (`GenerateRules.md` 1.1장):**
  - 헤더만 있는 9개 파일(`Data/*Data.h`, `Data/*Row.h`, `Widget/InventorySlotDDO.h`)은 순수 구조체/헤더 전용 선언으로 정상.
  - `RA/Source/RA/Private/Tests/DungeonGenTest.cpp` — 자동화 테스트용 `.cpp` 단독 파일이며 `GenerateRules.md` 1.1 폴더 목록에 `Tests/`가 적혀 있지 않다. → **제안:** 코드 구조상 정상, 필요 시 `GenerateRules.md` 1.1에 `Private/Tests/` 예외 명시 (`[문서만 고치면 됨]`)

### 4. 하드코딩
- **특정 던전·무기·룬·적 이름 참조 (`AGENTS.md` 3장):** `RA/Source/RA/`(Tests 제외) 전체 검사 결과 **문제 없음**. (`RAGameplayTags.h/.cpp`에 식별용 `Rune.Break`~`Rune.Vampire` 정의만 있고 로직 참조 0건)
- **정량 수치 하드코딩:** 피해·체력·확률·시간·거리·속도·개수·가격·해금률 등 밸런스 수치는 모두 DA/DT/CT/DS 또는 `UPROPERTY(EditDefaultsOnly)`로 노출되어 **동결 전 수정이 필요한 하드코딩 없음**.
- **참고용 기술·임시 상수 (리터럴로 남은 곳):**
  - `RA/Source/RA/Private/GAS/Ability/EnemySummonGA.cpp:138, 140` — 내비 투영 범위 `FVector(60.f, 60.f, 300.f)` 및 스폰 Z 오프셋 `+100.f` (`[나중]`)
  - `RA/Source/RA/Private/Subsystem/CinematicSubsys.cpp:203` — 보스 도약 시 플레이어 밀어내기 여유 거리 `+20.f` (`[나중]`)
  - `RA/Source/RA/Private/GAS/Ability/EnemyChargeGA.cpp:15, 114` — 접촉 판정 간격 `0.02f`, 최소 돌진 시간 `0.05f` (`[나중]`)
  - `RA/Source/RA/Private/Level/DungeonMarkAct.cpp:29`, `DungeonReturnAct.cpp:33`, `DungeonStairsAct.cpp:28`, `RuneShrineAct.cpp:31`, `Item/LootDropAct.cpp:29` — 임시 기본 메시 스케일 리터럴 (`[나중]`, 실제 메시 교체 시 해소)

### 5. Milestones.md
- **git 기록(`git log --oneline`)과 어긋난 상태:**
  - `Docs/Milestones.md:69` (M2-2) — `완료(feat-weapon-socket, 미푸시)`로 적혀 있으나 PR #42(`b7e70a0`)로 `main` 머지 완료. → **제안:** `완료 (#42)`로 갱신 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:70` (M2-3) — `완료(feat-town-economy-integrate, 미푸시)`로 적혀 있으나 PR #44(`4140cee`)로 `main` 머지 완료. → **제안:** `완료 (#44)`로 갱신 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:72` (M2-5) — `feat-inventory-assets(미푸시)`로 적혀 있으나 PR #41(`97b5b4d`)로 `main` 머지 완료. → **제안:** `#41` 반영 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:73` (M2-6) — `완료(feat-m2-6-integrate, 미푸시)`로 적혀 있으나 PR #46(`3d9f4dc`)로 `main` 머지 완료. → **제안:** `완료 (#46)`로 갱신 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:74, 92, 93` (M2-7, M3-1, M3-2) — 각각 PR #47(`a9e35f4`), #49(`3ae6d5d`), #51(`f316fe0`)로 `main` 머지 완료. → **제안:** PR 번호 병기 통일 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:75` (M2-G) — `진행 중 (..., 제작식·경제 루프 대기)`로 적혀 있으나, `T029`(거점 경제 수치·제작식·밸런스, `30e1399`, PR #44)와 `T032`(룬 해금률 CSV, `8af8781`, PR #46)가 이미 머지되어 실제로는 **완료** 상태. → **제안:** `완료`로 갱신 (`[문서만 고치면 됨]`)
  - `Docs/Milestones.md:96` (M3-G) — "보스 패턴 수치는 T039(밸런스 1차)에 포함"이라 적혀 있으나, 보스 패턴 수치 초안·CSV는 이미 `T035`(`0829491`, PR #49)에서 완료됨. → **제안:** T035 완료 사실 명시 (`[문서만 고치면 됨]`)
- **남은 대기 / 미착수 / 진행 중 항목:**
  - `M1-E`(`52`행, 사람): 미착수 (격자 모듈·금 간 벽 메시, 망치 몽타주)
  - `M2-E`(`76`행, 사람): 대기 (적·창·방어구 메시, 애니메이션, 아이콘, 위젯 레이아웃)
  - `M3-3`(`94`행, C·G): 진행 중 (`feat-m3-3-freeze`, T039 밸런스 1차 대기)
  - `M3-G`(`96`행, G): 요청 (T039·T040)
  - `M3-4`(`95`행, 전원): 대기 (12-11~12-13 플레이테스트·수정·최종 패키지 빌드)
  - M3 관문 체크 5개(`99~103`행): 미체크 (M3-4 최종 확인 대기)

### 6. 알려진 제한 (`Docs/Rules/Architecture.md:818~832`)
- **이미 해결됐는데 남아 있는 항목:**
  - `Architecture.md:822` — "적 공격 태그: M3-1에서 해결" → 삭제 가능 (`[문서만 고치면 됨]`)
  - `Architecture.md:826` — "불꽃 3중첩·흡혈 처치 회복은 처치 훅(T015)이 붙으면 동작... 해금률 누적 등 나머지 정산은 M2-6" → M2-4·M2-6에서 해결 완료, 삭제 가능 (`[문서만 고치면 됨]`)
  - `Architecture.md:827` — "저장은 M2-6에서 붙인다. 내비메시 범위 볼륨은 T017에서 던전·테스트 레벨에 놓는다" → M2-4·M2-6에서 해결 완료, 삭제 가능 (`[문서만 고치면 됨]`)
  - `Architecture.md:831` — 거점 경제의 "제작서 아이템은 아직 던전에서 나오지 않는다", "희귀 제작서를 정상 플레이에서 얻을 곳이 없어... `DA_Shop_Town`에 임시 진열" 문단 → M3-1에서 보스 드롭 구현 및 상점 임시 진열 제거 완료, 오래된 문단 정리 필요 (`[문서만 고치면 됨]`)
  - `Architecture.md:832` — "`UEquipmentDS::bGrantTestEquipment`(현재 켜짐...)" → `DefaultGame.ini:37`에서 M2-6 통합 시 이미 `False`로 끔, 해당 문장 삭제(같은 줄의 `Leather.DodgeCooldownRatio`, `Plate.BossShieldRatio`, 5소켓 이상 배낭 폭 초과 320px는 미해결이므로 유지) (`[문서만 고치면 됨]`)
  - `Architecture.md:820` — "적(M2-4): 본문과 에셋이 붙었다"는 제한 사항이 아닌 완료 메모 (`[문서만 고치면 됨]`)
- **해결 안 됐는데 빠진 항목:**
  - 가죽 방어구 "표식/함정 탐지 반경 증가"(README 4.2) 미구현 (`[문서만 고치면 됨]` / `[나중]`)
  - 회복 물약 등급별 회복량·스택 차등(README 4.3) 미구현 (`[문서만 고치면 됨]` / `[나중]`)
  - 탐지 조명탄의 시야 확장 및 미방문 칸 표식·함정 위치 표시(README 4.3) 미구현 (`[문서만 고치면 됨]` / `[나중]`)
  - 타이틀 화면(새 게임 / 이어하기) 미구현 (`Architecture.md:260`에만 "나중"으로 언급) (`[나중]`)
- **동결 전 우선 확인 권장(기존 항목):**
  - `Architecture.md:821` — 적 공격 경로 표시(텔레그래프)와 실제 돌진 공격 거리/시점 불일치 → 전투 체감에 직접 영향을 주므로 M3-4 수정 대상으로 우선 관리 권장 (`[동결 전에 고쳐야 함]`)
