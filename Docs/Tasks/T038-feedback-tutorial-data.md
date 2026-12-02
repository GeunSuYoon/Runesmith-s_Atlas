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
- [ ] 1~5 표가 모두 채워짐
- [ ] 문구가 README 3장 키 표기·용어와 맞음

## 에디터에서 해야 할 일
- (Claude가 통합 때) 표 값을 CS_·DA·BP에 넣는다

## 완료 보고 (수행자가 작성)
- 1. 셰이크:
- 2. 칸별 수치:
- 3. 보스 연출:
- 4. 튜토리얼 단계:
- 5. 시스템 메뉴 문구:
- 남은 문제:
