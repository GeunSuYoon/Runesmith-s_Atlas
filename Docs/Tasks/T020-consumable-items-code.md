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
- [ ] 프로젝트 파일 재생성 성공 (AGENTS.md 6장)
- [x] `RAEditor Win64 Development` 빌드 성공 (별도 체크아웃)
- [x] 수치 하드코딩 없음, 코드에 아이템 이름 없음
- [ ] (사용자 확인 필요) 회복 물약(1): 체력이 최대 체력 × 값만큼 오르고 1개 줄어든다. 체력이 가득해도 쓰면 줄어든다(초과 회복은 흡혈 룬 이벤트가 있다)
- [ ] (사용자 확인 필요) 조명탄(2): 지도에 인접 칸이 흐리게 보인다. 던전 없는 레벨에서는 쓰이지 않고 줄지 않는다
- [ ] (사용자 확인 필요) 귀환 부적(3): 던전에서 쓰면 거점으로 가고 정산 대기 지도가 생긴다. 던전 없는 테스트 레벨에서는 줄지 않는다

## 에디터에서 해야 할 일
- 없음(T022). 필요한 것을 찾으면 여기에 적는다.

## 완료 보고 (수행자가 작성)

- 변경한 파일은 위에 지정된 소스 7개와 이 요청서다. 헤더에는 요청서가 허용한 `UDungeonMapGridWdgt::RevealedCellOpacity` 한 개를 추가했다.
- 소비템 어빌리티가 활성화되면 커밋 성공 후 `OnItemUsed` 연출과 `UseItem`을 차례로 실행한다. 즉시 종료 옵션이 켜져 있으면 처리가 끝난 뒤 종료한다. 아이템 정의는 현재 어빌리티 스펙의 SourceObject에서 읽는다.
- 회복 물약은 어빌리티 레벨로 각 자기 대상 GE 스펙을 만들고 설정한 SetByCaller 값을 모두 적용한다. 최대 체력에서도 사용할 수 있다. 회복량은 T022의 `Content/RA/Item/Consumable/GA_Item_HealPotion` 기본값 중 `SelfEffects`, `SetByCallerMagnitudes`와 연결된 GE가 정한다.
- 조명탄은 던전과 플레이어 칸을 확인하고 현재 층에서 맨해튼 반경 안의 유효한 칸을 한 번씩 기록한다. 새 좌표를 추가한 경우에만 지도에 변경을 알린다. 미방문 탐지 칸은 바닥과 표식 기호가 흐리게 나타나며, 보이는 이웃과 이어진 통로만 그린다. 방문·조사 기록과 지도 판매가는 그대로다. 선택한 빛 액터는 폰에 붙어 설정 시간이 지나면 사라진다.
- 조명탄 조정 위치는 T022의 `Content/RA/Item/Consumable/GA_Item_Flare` 기본값 `RevealRadius`, `LightClass`, `LightDuration`이다. 지도 투명도는 `Content/RA/UI/Map/WBP_Dungeon_MapGrid` 기본값의 `RevealedCellOpacity`에서 조정한다.
- 귀환 부적은 지어진 던전에서만 활성화되며 아바타 폰으로 `FinishExpedition(Pawn, true)`를 호출한다. 거점 이동과 정산 대기 지도는 기존 생존 귀환 경로에서 처리한다.
- 테스트 폴더는 T022에서 구성할 `Content/RA/Test/013_Backpack/`이다. T020에서 생성·수정한 에셋은 없다. T019 인벤토리와 T022 입력·에셋을 통합한 뒤 사용자가 확인한다.
  1. 테스트 013에서 피격 후 1번으로 체력 회복과 수량 감소를 확인하고, 최대 체력에서도 남은 물약을 사용할 수 있는지 확인한다.
  2. 던전 없는 레벨에서 2번과 3번을 눌러 두 아이템의 수량이 유지되는지 확인한다.
  3. 옛 광산에서 Tab으로 방문 수·판매가를 기록한 뒤 이동하지 않고 2번을 사용한다. 반경 안 미방문 칸과 표식 기호가 흐리게 보이고 방문 수·판매가는 같아야 한다. 해당 칸을 방문하면 정상 밝기로 바뀐다.
  4. 같은 던전에서 3번을 사용해 거점 도착과 정산 대기 지도, 부적 1개 차감을 확인한다.
- Architecture.md 검토 사항은 지도 위젯의 미방문 탐지 칸 표시와 새 투명도 프로퍼티다. 기존 소비템 클래스 구조와 시그니처를 유지했다.
- 프로젝트 파일 재생성은 UE 5.8 설치 폴더의 파일 쓰기 권한에서 실패했다. 별도 체크아웃에서는 `PrimaryProjectPath.txt`, 원본에서는 NarshaMCP 중간 파일과 `Engine/Intermediate/TargetInfo.json` 쓰기에서 중단됐다.
- 별도 체크아웃에 설치된 NarshaMCP의 복사본을 배치해 RAEditor Win64 Development를 컴파일·링크했고, 증분 재실행이 종료 코드 0과 Result: Succeeded를 반환했다. 프로젝트 파일 재생성이 미완료여서 AGENTS.md 6장의 순차 검증은 남아 있다.
