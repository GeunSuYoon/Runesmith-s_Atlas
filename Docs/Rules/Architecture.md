# Architecture

- 클래스 간 상속 구조 및 실제 구현 구조를 정리한 파일이다.

---

## 기술 결정

### GAS 사용 (2026-11-24)

룬, 전투, 상태이상, 체력은 Gameplay Ability System(GAS)으로 구현한다. 아래 구조는 M0-6 구현 전의 초안이며, 구현하면서 실제 클래스 기준으로 갱신한다.

| 항목 | 결정 |
| :--- | :--- |
| ASC 위치 | 플레이어 캐릭터(`APlayerChar`)와 적(`AEnemyChar`)에 직접 둔다. 싱글 플레이라 `PlayerState`로 분리하지 않는다. |
| 속성 | `UStatAttrSet` 하나로 시작한다. (체력, 최대 체력, 방어막, 공격력, 피해 감소, 이동 속도 등) 초깃값은 데이터로 넣는다. |
| 공격 | 무기 3연타는 GA로 만든다. 히트 판정은 애님 노티파이 스테이트(`*ANS`)가 연다. 무기별 차이는 `UWeaponDefinitionDA`의 데이터로 둔다. |
| 피해 | 피해 계산은 실행 계산(`*EC`) 하나로 모은다. 방어막 → 체력 순서로 깎는다. |
| 룬 | `URuneCombatComp`가 `BaseRunes`(영구) + `RunTempRunes`(임시)를 합산해 룬별 중첩 수(1~3)를 관리한다. 4개 최초 발동 훅에서 `URuneDefinitionDA`에 지정된 GE를 중첩 수를 레벨로 적용한다. 룬 효과는 `URuneGE` 계열, 연출은 `*GC`로 만든다. |
| 상태이상 | 화상, 기절, 넉백 등은 GE와 GameplayTag로 표현한다. 후속 처리는 효과 자신의 이벤트로 한다. (AGENTS.md 3장) |
| 수치 | GE 수치는 CurveTable(`CT_`) 또는 DataAsset에서 SetByCaller로 넘긴다. GE 에셋 안에 수치를 직접 적지 않는다. |
| 태그 | GameplayTag는 C++ 네이티브 태그로 한 파일에 모아 정의한다. |

---

## 클래스 구조

(M0-6 이후 구현에 맞춰 작성한다.)
