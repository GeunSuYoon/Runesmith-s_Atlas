# T038 피드백 강도·튜토리얼 문구·보스 연출 수치 초안
- 마일스톤: M3-2
- 담당: Gemini
- 브랜치: feat-m3-2-data
- 먼저 읽을 것: README.md 3장·7.1.1, Docs/Rules/Architecture.md "타격 피드백·조작 안내·연출 (M3-2)", `RA/Source/RA/Public/Data/FeedbackData.h`, `Public/Data/CinematicData.h`, `Public/Data/TutorialDefinitionDA.h`

## 구조 (Claude가 미리 만든 파일)
- 위 세 헤더의 구조체 칸이 채울 대상이다. 코드는 고치지 않는다.

## 할 일
에셋을 만들지 않고, 아래 표를 이 파일 "완료 보고"에 채운다. Claude가 통합하면서 에셋에 넣는다.
1. 카메라 셰이크 3종(`UDefaultCameraShakeBase` = Perlin Noise 패턴): `CS_Impact_Light`(플레이어 피격), `CS_Impact_Heavy`(망치 3타·충격파·화염 폭발·보스 돌진), `CS_Boss_Roar`(보스 착지·포효). 각각 Duration·BlendIn/Out·Location Amplitude(X/Y/Z)·Frequency·Rotation Amplitude(Pitch/Yaw/Roll)·Frequency. 쿼터뷰 카메라라 위치 흔들림 위주, 강한 순간에만 쓰는 기준(사용자 결정 12-02).
2. 피드백 칸별 `ShakeScale`·`ShakeMaxDistance`·`VolumeMultiplier`·`PitchMultiplier`: 망치 3타(`ImpactFeedback`), 창 3타, 플레이어 `ReactFeedback`, 파쇄 충격파·불꽃 폭발·수호 방어막 폭발(`StartFeedback`), 보스 근접·돌진·거미집(`AttackFeedback`), 보스 `LandFeedback`·`RoarFeedback`.
3. 거대 거미 체력 연출 `FEnemyHealthCinematic`: `HealthRatio`(0.5 고정, 소환 패턴과 같음), `LeapDuration`, `LeapHeight`, `RoarFeedbackDelay`, `HoldDuration`(시퀀스 없을 때), 시퀀스 길이 제안(초)과 카메라 컷 구성 한두 줄(예: 0~0.5초 보스 정면 줌인 → 포효 → 1.5초 원래 시점 복귀).
4. 튜토리얼 `DA_Tutorial_Training` 단계 표: 단계마다 Title·Description(한국어, 키 표기는 README 3장 그대로)·CompleteEvent·RequiredCount·GrantItems, 끝 문구 `CompletedMessage`. 초안 순서: 이동 → 공격 맞히기 → 3타 피니시 → 회피 → 조사(E) → 지도·배낭(Tab) → 퀵슬롯(회복 물약 1개 지급) → 끝.
5. Esc 시스템 메뉴 조작 안내 문구(ControlsPanel, 키 + 설명 줄 목록)와 탐사 중 종료 경고 문구.

## 수정 가능한 파일
- `Docs/Tasks/T038-feedback-tutorial-data.md` (이 파일의 완료 보고 칸만)

## 데이터
- 값 범위 참고: 기존 망치 3타 히트 스톱 0.06초·줌 10%, 플레이어 피격 히트 스톱 0.08초. 셰이크는 이보다 튀지 않게.

## 완료 기준
- [x] 1~5 표가 모두 채워짐
- [x] 문구가 README 3장 키 표기·용어와 맞음

## 에디터에서 해야 할 일
- (Claude가 통합 때) 표 값을 CS_·DA·BP에 넣는다

## 완료 보고 (수행자가 작성)
- **테스트 없음:** 데이터 수치·문구 초안 작업(코드·바이너리 에셋 미변경).
- **변경한 파일:** `Docs/Tasks/T038-feedback-tutorial-data.md` (완료 기준 체크 및 완료 보고 작성)

---

### 1. 카메라 셰이크 3종 (`UDefaultCameraShakeBase` · `UPerlinNoiseCameraShakePattern`)

> 기준: 쿼터뷰 카메라(`TargetArmLength = 800 cm`, Pitch `-60°`)에서 위치 흔들림(화면 좌우 `Y`·상하 `Z`) 위주로 구성하고, 회전 흔들림은 멀미 방지를 위해 `0.5°` 이하(`Yaw = 0°` 고정)로 억제했다. 기존 망치 3타 히트 스톱(`0.06s`)·줌(`10%`, 80 cm) 및 플레이어 피격 히트 스톱(`0.08s`)보다 시각적으로 튀지 않는 범위다.

| 프로퍼티 (`UPerlinNoiseCameraShakePattern`) | `CS_Impact_Light`<br>(플레이어 피격) | `CS_Impact_Heavy`<br>(망치 3타·충격파·화염 폭발·보스 돌진) | `CS_Boss_Roar`<br>(보스 착지·포효) | 근거 |
| :--- | :---: | :---: | :---: | :--- |
| `Duration` (초) | `0.18` | `0.24` | `0.85` | Light: 피격 히트 스톱(0.08s) 직후 짧은 충격. Heavy: 3타 줌 복귀와 맞물리는 묵직한 잔진동. Boss Roar: 포효 컷 동안 이어지는 저주파 울림 |
| `BlendInTime` (초) | `0.02` | `0.02` | `0.08` | 타격 2종은 즉각 반응, 포효는 진동이 퍼지듯 부드럽게 진입 |
| `BlendOutTime` (초) | `0.12` | `0.16` | `0.35` | 전체 길이의 절반 이상을 감쇠에 할당해 뚝 끊기는 느낌 방지 |
| `LocationAmplitudeMultiplier` | `1.0` | `1.0` | `1.0` | 개별 축 진폭(cm) 그대로 사용 |
| `LocationFrequencyMultiplier` | `1.0` | `1.0` | `1.0` | 개별 축 진동수(Hz) 그대로 사용 |
| `Location X` (Amplitude cm / Frequency Hz) | `2.0` / `28.0` | `4.0` / `22.0` | `5.0` / `14.0` | 카메라 시선축(깊이). 기존 10% 줌(80 cm)과 겹쳐도 튀지 않는 소폭 |
| `Location Y` (Amplitude cm / Frequency Hz) | `5.0` / `30.0` | `10.0` / `24.0` | `12.0` / `16.0` | 화면 좌우 주 흔들림. 800 cm 거리 기준 시야를 가리지 않는 선명한 폭 |
| `Location Z` (Amplitude cm / Frequency Hz) | `4.0` / `30.0` | `9.0` / `24.0` | `14.0` / `15.0` | 화면 상하 흔들림. `CS_Boss_Roar`는 땅울림 체감을 위해 `Z`를 `Y`보다 약간 크게 |
| `RotationAmplitudeMultiplier` | `1.0` | `1.0` | `1.0` | 개별 축 진폭(°) 그대로 사용 |
| `RotationFrequencyMultiplier` | `1.0` | `1.0` | `1.0` | 개별 축 진동수(Hz) 그대로 사용 |
| `Rotation Pitch` (Amplitude ° / Frequency Hz) | `0.15` / `26.0` | `0.30` / `20.0` | `0.45` / `13.0` | 쿼터뷰 멀미 방지를 위해 `0.5°` 미만 제한 |
| `Rotation Yaw` (Amplitude ° / Frequency Hz) | `0.0` / `0.0` | `0.0` / `0.0` | `0.0` / `0.0` | 수평 회전은 마우스 커서 조준 감각을 해치므로 `0` 고정 |
| `Rotation Roll` (Amplitude ° / Frequency Hz) | `0.20` / `28.0` | `0.40` / `22.0` | `0.50` / `14.0` | 타격 순간의 미세한 기울임만 부여 |

---

### 2. 피드백 칸별 수치 (`FImpactFeedback`)

> 기준: 강한 순간에만 셰이크를 넣는다(사용자 결정 12-02). 보스 일반 근접·거미집 투척은 셰이크를 비우고(`None`), 동시 발동 가능성이 높은 룬 폭발·충격파는 `ShakeScale`을 `0.75~0.85`로 눌러 중첩 과잉을 방지했다.

| 대상 / 칸 | `CameraShake` | `ShakeScale` | `ShakeMaxDistance` (cm) | `VolumeMultiplier` | `PitchMultiplier` | 근거 |
| :--- | :--- | :---: | :---: | :---: | :---: | :--- |
| 망치 3타 (`DA_Weapon_Hammer` `ImpactFeedback`) | `CS_Impact_Heavy` | `1.0` | `0` | `1.00` | `0.90` | 플레이어 주력 피니시 기준선. 묵직한 저음 피치 |
| 창 3타 (`DA_Weapon_Spear` `ImpactFeedback`) | `CS_Impact_Heavy` | `0.70` | `0` | `0.95` | `1.15` | 망치보다 가볍고 날카로운 대시 찌르기 대비 |
| 플레이어 피격 (`BP_PlayerChar` `ReactFeedback`) | `CS_Impact_Light` | `1.0` | `0` | `0.95` | `0.95` | 피격 히트 스톱(0.08s)과 짝을 이루는 명확한 경고 |
| 파쇄 충격파 (`ARuneBurstAct` `StartFeedback`) | `CS_Impact_Heavy` | `0.85` | `1200` | `1.00` | `0.88` | 무기 3타 `ImpactFeedback`과 동시 발동 시 과도한 중첩 억제 |
| 불꽃 폭발 (`ARuneBurstAct` `StartFeedback`) | `CS_Impact_Heavy` | `0.80` | `1400` | `0.95` | `1.05` | 처치 연쇄 시 먼 곳 폭발의 불필요한 셰이크 차단(`1400 cm`) |
| 수호 방어막 폭발 (`ARuneBurstAct` `StartFeedback`) | `CS_Impact_Heavy` | `0.75` | `1000` | `0.90` | `1.10` | 플레이어 피격(`CS_Impact_Light`)과 겹치므로 `0.75`로 억제, 파열음 고피치 |
| 보스 근접 (`GA_Enemy_GiantSpider_Melee` `AttackFeedback`) | `None` | `0` | `0` | `0.95` | `0.85` | 일반 근접은 셰이크 생략(적중 시 플레이어 `ReactFeedback` 재생) |
| 보스 돌진 (`GA_Enemy_GiantSpider_Charge` `AttackFeedback`) | `CS_Impact_Heavy` | `0.85` | `1600` | `1.05` | `0.82` | 고위협 패턴 개시 강조. 보스방 한 변(`1600 cm`) 내 적용 |
| 보스 거미집 (`GA_Enemy_GiantSpider_Web` `AttackFeedback`) | `None` | `0` | `0` | `0.85` | `1.05` | 장판 사출은 셰이크 생략, 사운드만 재생 |
| 보스 착지 (`HealthCinematics[0].LandFeedback`) | `CS_Boss_Roar` | `0.65` | `0` | `1.10` | `0.78` | 방 가운데 착지 충격(포효보다 한 단계 낮은 세기·중저음) |
| 보스 포효 (`HealthCinematics[0].RoarFeedback`) | `CS_Boss_Roar` | `1.0` | `0` | `1.20` | `0.85` | 보스 연출 하이라이트, 게임 내 최대 피드백 기준 |

---

### 3. 거대 거미 체력 연출 (`FEnemyHealthCinematic`)

| 프로퍼티 | 제안 값 | 근거 |
| :--- | :---: | :--- |
| `HealthRatio` | `0.5` | 고정. 거미 소환 패턴(`UEnemySummonGA::PatternMaxHealthRatio = 0.5`)과 일치시켜 연출 직후 소환으로 연결 |
| `bLeapToCellCenter` | `true` | 보스방(`1600×1600 cm`) 가운데로 이동해 시야와 카메라 컷 구도를 안정화 |
| `LeapDuration` (초) | `0.65` | 거대 거미 체격의 묵직함을 살리되 전투 흐름이 늘어지지 않는 길이 |
| `LeapHeight` (cm) | `340.0` | 기본 `300 cm`보다 소폭 높여 위압감을 주되, 800 cm 쿼터뷰 시야 밖으로 벗어나지 않게 유지 |
| `RoarAnimPlayRate` | `1.0` | 기본 배속 |
| `RoarFeedbackDelay` (초) | `0.25` | 착지(`LandFeedback`) 직후 숨을 고르고 포효가 터지는 박자(시퀀스 줌인 구간과 동기화) |
| `HoldDuration` (초) | `1.8` | 시퀀스 미지정 시 대기 시간. `RoarFeedbackDelay(0.25s)` + `CS_Boss_Roar(0.85s)` + 여운(`0.70s`) = `1.8s` |
| `ActorBindingTag` / `PlayerBindingTag` | `Boss` / `Player` | `FEnemyHealthCinematic` 기본값 유지 |

- **시퀀스(`LS_Boss_GiantSpider_Phase2`) 길이 및 카메라 컷 구성 제안:**
  - **길이:** `1.8초` (도약 `0.65초` 후 착지 순간 시작 → 전체 연출 약 `2.45초`)
  - **컷 구성:** `0.00~0.35초` 보스 정면 로우 앵글(`+X` 전방 약 `420 cm`, 높이 `140 cm`)로 빠르게 줌인 → `0.35~1.35초` 포효 피드백(`0.25초` 시작, `CS_Boss_Roar`)에 맞춰 보스 상체 클로즈업 유지 + 미세 틸트 업 → `1.35~1.80초` 원래 쿼터뷰 시점으로 부드럽게 복귀하며 전투 재개(소환 패턴 개시).

---

### 4. 튜토리얼 단계 (`DA_Tutorial_Training`)

> 키 표기는 README 3장(`WASD` · `좌클릭` · `Space` · `E` · `Tab` · `1`, `2`, `3`)을 그대로 따른다.

| 단계 | `Title` | `Description` | `CompleteEvent` | `RequiredCount` | `GrantItems` |
| :---: | :--- | :--- | :--- | :---: | :--- |
| 1 | `이동` | `WASD 키로 이동해 보세요. 캐릭터는 항상 마우스 커서 방향을 바라봅니다.` | `Tutorial.Move` | `1` | 없음 |
| 2 | `기본 공격` | `허수아비 쪽에 마우스 커서를 두고 좌클릭으로 2회 공격을 맞혀 보세요.` | `Event.Rune.BasicHit` | `2` | 없음 |
| 3 | `3타 피니시` | `좌클릭을 연속으로 눌러 3타 피니시를 허수아비에 맞혀 보세요. 파쇄 룬의 추가 피해가 발동합니다.` | `Event.Rune.ComboFinisherHit` | `1` | 없음 |
| 4 | `회피` | `이동하면서 Space 키를 눌러 회피해 보세요. 회피 중에는 짧은 무적 판정이 적용됩니다.` | `Tutorial.Dodge` | `1` | 없음 |
| 5 | `조사` | `표지판이나 거점 시설 앞으로 다가가 E 키로 조사해 보세요.` | `Tutorial.Interact` | `1` | 없음 |
| 6 | `전체 지도 & 배낭` | `Tab 키를 눌러 전체 지도와 탐사 배낭, 무기 룬 소켓을 확인해 보세요.` | `Tutorial.Map` | `1` | 없음 |
| 7 | `소비 아이템 퀵슬롯` | `배낭에 회복 물약이 지급되었습니다. Tab 화면에서 물약을 퀵슬롯으로 옮긴 뒤 1, 2, 3 키로 사용해 보세요.` | `Tutorial.QuickSlot` | `1` | `Item:DA_Item_HealPotion` × `1` |

- **`CompletedMessage`:**
  > `기초 훈련을 마쳤습니다! 이제 거점의 대장간·상점·출정 게시판을 둘러보고 옛 광산 탐사를 준비해 보세요. (언제든 Esc를 눌러 조작 안내를 다시 볼 수 있습니다.)`

---

### 5. Esc 시스템 메뉴 문구 (`WBP_System_Menu`)

#### 조작 안내 (`ControlsPanel` — 키 + 설명 줄 목록)
| 키 | 설명 |
| :--- | :--- |
| `WASD` | 이동 |
| `마우스 커서` | 조준 및 공격 방향 |
| `좌클릭` | 기본 공격 (3연타 콤보) |
| `Space` | 회피 |
| `E` | 조사 · 상호작용 (표식, 전리품, 거점 시설) |
| `Tab` | 전체 지도 & 배낭 · 무기 룬 소켓 |
| `1`, `2`, `3` | 소비 아이템 퀵슬롯 사용 |
| `Esc` | 시스템 메뉴 열기 / 창 닫기 |

#### 메뉴 버튼·설정·종료 경고 문구
| 위젯 / 위치 | 문구 | 비고 |
| :--- | :--- | :--- |
| `ResumeButton` | `계속하기` | 메뉴 닫기 |
| `OptionsButton` | `설정` | `OptionsPanel` 토글 |
| `CameraShakeCheck` 라벨 | `카메라 흔들림 사용` | `UGameOptionSubsys::bCameraShakeEnabled` |
| `SkipTutorialButton` | `훈련 건너뛰기` | 튜토리얼 진행 중일 때만 표시 |
| `QuitButton` | `게임 종료` | `QuitConfirmPanel` 표시 |
| `QuitConfirmPanel` 기본 문구 | `게임을 종료하시겠습니까?` | `QuitConfirmButton` = `종료`, `QuitCancelButton` = `취소` |
| `ExpeditionQuitWarning` | `탐사 중에 종료하면 이번 탐사 진행 내용은 저장되지 않으며, 출발 직전 거점 상태에서 다시 시작합니다.` | 던전 탐사 중(`IsExpeditionActive == true`)일 때만 표시 (README 7.3 저장 규칙 일치) |

---

### 남은 문제
- 셰이크 진폭(`Location Y/Z`)과 보스 시퀀스 줌인 거리(`420 cm`)는 `BP_EnemyGiantSpiderChar` 실측 캡슐·메시 크기 및 임시 사운드 에셋 음량에 따라 통합 테스트(테스트 019)에서 미세 보정할 수 있다.
- 튜토리얼 7단계(`Tutorial.QuickSlot`)에서 `GrantItems`로 지급된 회복 물약은 `UInventoryComp::AddItem` 규칙상 배낭으로 들어가므로, 설명 문구에 `Tab`으로 퀵슬롯에 옮기는 안내를 포함했다. 만약 통합 시 훈련장 체험을 더 짧게 하고자 지급 즉시 퀵슬롯에 자동 배치하도록 바꾼다면 7단계 설명만 `1, 2, 3 키로 회복 물약을 사용해 보세요.`로 줄이면 된다.
