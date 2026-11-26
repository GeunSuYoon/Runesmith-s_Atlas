# T020 소비 아이템 3종 어빌리티와 지도 드러내기
- 마일스톤: M2-5
- 담당: Codex
- 브랜치: feat-consumable-items
- 먼저 읽을 것: README.md 4.3, Docs/Rules/Architecture.md "탐사 배낭·아이템 (M2-5)" 결정과 `UItemUseGA` 계열·`UDungeonSubsys` 항목

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/GAS/Ability/ItemUseGA.h` / `Private/GAS/Ability/ItemUseGA.cpp` (생성자는 완성)
- `RA/Source/RA/Public/GAS/Ability/ItemEffectGA.h` / `.cpp`
- `RA/Source/RA/Public/GAS/Ability/ItemReturnGA.h` / `.cpp`
- `RA/Source/RA/Public/GAS/Ability/ItemFlareGA.h` / `.cpp`
- `UDungeonSubsys::RevealCells` 선언·빈 본문, `OnCellsRevealed` 델리게이트, `FDungeonFloorRecord::RevealedCells`·`IsRevealed`
- 지도 화면(`UDungeonMapWdgt`)은 `OnCellsRevealed`를 이미 구독한다.

선언과 시그니처는 바꾸지 않는다. 동작 계약은 각 헤더 주석이 기준이다.

## 할 일
1. `UItemUseGA::ActivateAbility`·`GetItemDefinition` (헤더 계약).
2. `UItemEffectGA::UseItem`: `SelfEffects` 각각 `MakeOutgoingGameplayEffectSpec` → `SetByCallerMagnitudes` 전부 → 자신에게 적용.
3. `UItemReturnGA`: `CanActivateAbility` = Super && 월드의 `UDungeonSubsys`에 지어진 던전이 있음(정의가 있고 층이 지어짐). `UseItem` = `UExpeditionSubsys::FinishExpedition(아바타 폰, true)`.
4. `UItemFlareGA`: `CanActivateAbility` = Super && 던전이 있음 && `GetPlayerCell` 성공. `UseItem` = 지금 칸에서 맨해튼 거리 `RevealRadius` 안의 좌표 목록 → `RevealCells`. `LightClass`가 있으면 폰에 붙여 스폰하고 `LightDuration` 뒤 `Destroy`(액터 `SetLifeSpan`으로 충분).
5. `UDungeonSubsys::RevealCells` (헤더 계약): 현재 층 기록의 `RevealedCells`에 더하고, 하나라도 더했으면 `OnCellsRevealed.Broadcast()`.
6. 지도 그리기 `UDungeonMapGridWdgt`: **방문하지 않았지만 드러낸 칸**을 흐리게 그린다(칸 바닥은 방문 칸 색에 `RevealedCellOpacity`를 곱한 색, 표식이 있으면 기호만 같은 투명도로). 통로는 드러낸 칸끼리·방문 칸과 이어진 변만. 이 투명도는 `UDungeonMapGridWdgt`에 `EditDefaultsOnly` `float RevealedCellOpacity = 0.4f`로 새로 추가한다(**구조 변경 예외: 이 프로퍼티 하나만 헤더에 추가해도 된다**, 완료 보고에 적는다).
7. 판매가(`GetTotalVisitedCells` 등)에는 드러낸 칸을 넣지 않는다(코드 확인만).

## 수정 가능한 파일
- `RA/Source/RA/Private/GAS/Ability/ItemUseGA.cpp`, `ItemEffectGA.cpp`, `ItemReturnGA.cpp`, `ItemFlareGA.cpp`
- `RA/Source/RA/Private/Subsystem/DungeonSubsys.cpp` (`RevealCells`만)
- `RA/Source/RA/Public/Widget/DungeonMapGridWdgt.h` (`RevealedCellOpacity` 추가만), `RA/Source/RA/Private/Widget/DungeonMapGridWdgt.cpp`

## 데이터
- GA·GE·아이템 에셋은 T022(Gemini). 회복량은 `GA_Item_HealPotion`의 `SetByCallerMagnitudes`(`SetByCaller.Magnitude`), 조명탄 범위·빛 시간은 `GA_Item_Flare` 기본값.

## 완료 기준
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 수치 하드코딩 없음, 코드에 아이템 이름 없음
- [ ] (사용자 확인 필요) 회복 물약(1): 체력이 최대 체력 × 값만큼 오르고 1개 줄어든다. 체력이 가득해도 쓰면 줄어든다(초과 회복은 흡혈 룬 이벤트가 있다)
- [ ] (사용자 확인 필요) 조명탄(2): 지도에 인접 칸이 흐리게 보인다. 던전 없는 레벨에서는 쓰이지 않고 줄지 않는다
- [ ] (사용자 확인 필요) 귀환 부적(3): 던전에서 쓰면 거점으로 가고 정산 대기 지도가 생긴다. 던전 없는 테스트 레벨에서는 줄지 않는다

## 에디터에서 해야 할 일
- 없음(T022). 필요한 것을 찾으면 여기에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
