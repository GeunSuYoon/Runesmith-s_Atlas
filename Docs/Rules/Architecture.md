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
| 공격 | 무기 3연타는 GA로 만든다. 히트 판정과 다음 타 전환 시점은 몽타주의 애님 노티파이(`UComboEventAN`)가 GameplayEvent로 알린다. 무기별 차이는 `UWeaponDefinitionDA`의 데이터로 둔다. |
| 피해 | 피해 계산은 실행 계산(`*EC`) 하나로 모은다. 방어막 → 체력 순서로 깎는다. |
| 룬 | `URuneCombatComp`가 `BaseRunes`(영구) + `RunTempRunes`(임시)를 합산해 룬별 중첩 수(1~3)를 관리한다. 4개 최초 발동 훅에서 `URuneDefinitionDA::HookEffects`에 지정된 GE를 중첩 수를 레벨로 적용한다. 룬 효과 GE는 블루프린트 GE 에셋(`GE_Rune_<룬>_<효과>`)으로 만들고, 수치는 `FRuneSetByCaller`(ScalableFloat, 레벨 = 중첩)로 넘긴다. C++ GE 클래스(`URuneGE`)는 에셋으로 표현할 수 없을 때만 만든다. 연출은 `*GC`. |
| 상태이상 | 화상, 기절, 넉백 등은 GE와 GameplayTag로 표현한다. 후속 처리는 효과 자신의 이벤트로 한다. (AGENTS.md 3장) |
| 수치 | GE 수치는 CurveTable(`CT_`) 또는 DataAsset에서 SetByCaller로 넘긴다. GE 에셋 안에 수치를 직접 적지 않는다. |
| 태그 | GameplayTag는 C++ 네이티브 태그로 한 파일에 모아 정의한다. |

### 던전 격자 배치: 모듈 액터 (2026-11-24, M1-2)

격자 칸은 **레벨 인스턴스가 아니라 모듈 액터(`ADungeonModuleAct`)**로 배치한다.

| 항목 | 결정 |
| :--- | :--- |
| 배치 단위 | 칸 하나 = `ADungeonModuleAct` 하나. `UDungeonSubsys`가 칸마다 스폰하고 `BuildModule`로 칸의 경계(벽·통로·금 간 벽)를 넘긴다. |
| 이유 | 칸마다 열린 변이 시드로 바뀌는데, 모듈 액터는 한 클래스가 네 변의 열림을 코드로 처리한다. 레벨 인스턴스는 변 조합마다 레벨이 필요하고 스트리밍 순서를 관리해야 하며, 에디터 MCP에 레벨 생성 도구가 없다. 메시가 없는 지금은 엔진 큐브로 바닥·벽을 만든다. |
| 확장 | 메시가 생기면 `ADungeonModuleAct`를 상속한 블루프린트에서 메시·머티리얼·치수를 바꾸거나 `OnModuleBuilt`에서 장식을 더하고, 던전 정의의 `Modules`에 역할·비중과 함께 넣는다. |
| 시드 분리 | 지형(프리셋 선택·칸 연결·통로·금 간 벽·칸 역할)은 `MapSeed` 난수열, 모듈 선택과 표식 배치는 `MapSeed`에서 갈라 낸 보조 난수열, 적·발견물은 `RunSeed` 난수열만 쓴다. 모듈·표식 데이터를 고쳐도 칸 연결은 바뀌지 않는다. |
| 표식 | 표식(경계석 등)은 지도에 기록되어 판매가에 들어가므로 **`MapSeed`로 고정**한다. `RunSeed`는 적과 발견물(부산물 더미·룬 성소 등)만 정한다. (README 1장 "이중 시드") |

### DataTable 원본은 CSV (2026-11-24, T003)

수치를 CSV로 내는 DataTable은 **`Content/RA/Data/` 아래 CSV를 원본**으로 삼는다. 폴더와 파일 이름은 `GenerateRules.md` 1.3을 따른다.

| 항목 | 결정 |
| :--- | :--- |
| 수정 | 수치는 CSV에서 고치고, 에디터에서 테이블 우클릭 → **Reimport**로 반영한 뒤 `.uasset`을 저장·커밋한다. 에디터에서 행을 직접 고치면 다음 Reimport 때 덮어써지므로 하지 않는다. |
| 연결 | 테이블은 CSV를 가져와 만들어 `AssetImportData`에 원본 경로를 둔다. 기존 테이블에 원본을 붙일 때는 임시 이름으로 가져오기 → 참조 옮기기 → 기존 테이블 삭제 → 원래 이름으로 변경 순서로 한다(MCP `import_file`은 기존 에셋을 덮어쓰지 않는다). |
| 경로 | CSV를 `Content/` 안에 두면 원본 경로가 에셋 기준 상대 경로로 저장되어 다른 PC·체크아웃 위치에서도 Reimport가 같은 파일을 찾는다. 처음 `Docs/Data/`에 두었을 때는 엔진 실행 폴더 기준 경로가 저장되어 PC마다 깨질 수 있었다. |
| 적용 | `DT_Dungeon_OldMine_GridPreset` ← `Data/01_OldMine/GridPreset.csv`, `DT_Dungeon_OldMine_Mark` ← `Data/01_OldMine/Mark.csv`, `DT_Dungeon_OldMine_BossGridPreset` ← `Data/01_OldMine/BossGridPreset.csv`, `DT_Rune_Unlock` ← `Data/Rune/Unlock.csv` |

### 던전 층 구조 (2026-11-24, M1-3 추가, 사용자 결정)

| 항목 | 결정 |
| :--- | :--- |
| 구성 | `UDungeonDefinitionDA::Floors`(`FDungeonFloorDef`: 이름, 격자 프리셋 테이블(비우면 던전 기본), 필수·선택 표식 여부, 보스층 표시)에 위층부터 넣는다. 비어 있으면 1개 층 던전. 옛 광산 = 1층·2층(`DT_Dungeon_OldMine_GridPreset`, 4×4) + 보스층(`DT_Dungeon_OldMine_BossGridPreset`, 2×1: 입구 + 보스방). 격자 크기·칸 수는 CSV(`GridPreset.csv`·`BossGridPreset.csv`)에서 바꾼다. |
| 시드 | 층 시드 = `GetFloorSeed(MapSeed, 층)`(1층은 MapSeed 그대로). 적·발견물은 `GetFloorSeed(RunSeed, 층)`. 같은 MapSeed면 모든 층이 같다. |
| 계단 | 마지막 층이 아니면 입구·필수 칸을 뺀 칸 중 입구에서 가장 먼 칸이 아래층 계단 칸(`EDungeonCellRole::Exit`). 2층부터는 입구에 위층 계단. 계단은 `ADungeonStairsAct`(E → `RequestFloorChange`). 층을 옮기면 플레이어를 도착한 층에서 떠나온 층으로 이어지는 계단 위(`ADungeonStairsAct::GetArrivalTransform`: 계단 기준 `ArrivalOffset`·`ArrivalYaw`, 기본 = 계단 판 가운데·계단 방향)에 두고 카메라 방향도 맞춘다(`UDungeonSubsys::MovePlayerToStairs`, 2026-12-13 사용자 요청). |
| 월드 | 현재 층 하나만 짓는다. 층을 옮기면 다음 틱에 지우고 새 층을 지은 뒤 내려가면 입구, 올라가면 아래층 계단 칸에 플레이어를 둔다. 부순 금 간 벽은 층 기록(`OpenedWalls`)으로 기억해 다시 지을 때 통로로 둔다(보관 지도 재출정 때도 이어진다, 아래 "부순 금 간 벽은 지도에 남는다"). |
| 기록 | `FDungeonMapRecord::Floors[층]`(방문 칸·조사 표식·부순 벽). 판매가는 전체 층 합산(`GetTotalVisitedCells`·`GetTotalSurveyedMarks`·`GetTotalOpenedWalls`). 지도 화면은 지어 본 층의 지형 사본(`FindFloorLayout`)으로 다른 층을 넘겨 본다. |
| 귀환 | 귀환 지점은 1층 입구(M1-4). 필수 표식(경계석)은 2층. |

### 룬 발동과 금 간 벽 파괴 (2026-11-24, M1-3)

| 항목 | 결정 |
| :--- | :--- |
| 훅 Payload | 훅을 보내는 쪽은 `Instigator` = 룬 주인, `Target` = 대상(맞은 액터·방 진입은 자신·처치는 죽은 적), 공격 훅은 `EventMagnitude` = 그 타의 피해 배율을 넣는다. 룬 추가 피해는 `bScaleByEventMagnitude`로 이 배율에 곱한다. |
| 공격 대상 | `UComboAttackGA`는 `HitObjectTypes`(기본 Pawn·WorldDynamic) 중 **ASC가 있는 액터**를 모두 대상으로 삼는다. 캐릭터가 아닌 대상(금 간 벽)도 ASC를 가지면 피해 GE와 룬 훅을 받는다. |
| 벽 파괴 | 금 간 벽(`ACrackedWallAct`)은 ASC를 가진 대상이다. 파쇄 룬 데이터가 3타 훅에서 벽에 GE를 적용하며 동적 에셋 태그 `Effect.CrackedWall.Break`를 붙이고, 벽은 받은 GE의 태그를 보고 스스로 부서진다(효과 자신의 이벤트, AGENTS.md 3장). 벽·룬 코드에 서로의 이름이 없다. 다른 룬·무기가 벽을 부수게 하려면 데이터에 같은 태그를 붙이면 된다. |
| 시작 룬 | README 5장 "파쇄 해금 상태로 출발"은 `BP_PlayerChar`의 `RuneCombatComp.BaseRunes = DA_Rune_Break`로 둔다. 무기 소켓(M2-2)이 생기면 무기 인스턴스가 `SetBaseRunes`를 부른다. |

### UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신 (2026-11-25, 사용자 결정, M1-3 결정 대체)

M1-3에서는 Tab 지도 화면 전체(지형·글자·배낭 자리)를 `NativePaint`로 매 프레임 그렸다. 이제 **매 프레임 바뀌는 지형만 직접 그리고**, 지도 바깥 정보·탐사 배낭·거점 화면은 **WBP 위젯 트리로 미리 만들어 두고 값이 바뀌는 이벤트에서만 갱신**한다(T006·T007).

| 항목 | 결정 |
| :--- | :--- |
| 지형 | `UDungeonMapGridWdgt`(`WBP_Dungeon_MapGrid`)가 `NativePaint`로 매 프레임 그린다: 방문 칸·통로·금 간 벽·조사한 표식 기호와 이름·현재 칸·플레이어 점. 플레이어 점이 매 프레임 움직이고 격자 크기가 프리셋마다 달라서 위젯을 쌓지 않는다. 상태는 볼 층과 아이콘 브러시 캐시뿐이다. |
| 지도 바깥 정보 | `UDungeonMapWdgt`(`WBP_Dungeon_Map`)가 위젯 트리를 가진다(`BindWidget`: `MapGrid`·`MapInfo`, 선택: `FloorHintText`·`NoDungeonNotice`·`UnvisitedFloorNotice`·`Backpack`). 지도 정보는 배낭처럼 분리된 패널 `UDungeonMapInfoWdgt`(`WBP_Dungeon_MapInfo`)가 맡는다(2026-11-25, 사용자 결정). **라벨("방문한 칸", "MapSeed", "G" 등 고정 문구)은 WBP에 미리 적은 TextBlock**이고, C++는 값 TextBlock(`*Value`, 모두 `BindWidgetOptional`)에 숫자·이름만 넣는다. 안내·알림 문구도 WBP에 적고 C++는 보이기/숨기기만 한다. `RefreshInfo` → `MapInfo->Refresh(볼 층)` + 안내·알림 표시 여부. 갱신 시점은 `UDungeonSubsys`의 `OnDungeonBuilt`·`OnFloorChanged`·`OnCellEntered`·`OnMarkSurveyed`·`OnEdgeChanged`와 `ShiftViewedFloor`. 지도가 떠 있는 동안만 구독한다. |
| 탐사 배낭 | `UBackpackWdgt`(`WBP_Backpack`)가 지도 오른쪽에 놓인다. 칸 컨테이너(`SlotContainer`, 선택 `SafePouchContainer`)에 `SlotWidgetClass` 칸을 `RefreshBackpack`이 개수만큼 맞춘다(배낭 6 + 안전 주머니 1, README 6.1). M1에서는 빈 칸만. M2-5에서 인벤토리 변경 델리게이트가 `RefreshBackpack`을 부르고 칸 내용을 채운다. |
| 거점 화면 | `UTownScreenWdgt`(`WBP_Town_Screen`)가 위젯 트리를 가진다(골드·정산 대기 구역·보관 지도 목록·출정 목록). `UExpeditionSubsys::OnTownStateChanged`에서만 `Refresh`한다. 보관 지도 한 장 = `UTownStoredMapEntryWdgt`, 출정 던전 하나 = `UTownDepartEntryWdgt` 항목 위젯이고, 항목은 다시 쓴다(수가 바뀔 때만 만들거나 지운다). 출정 항목은 설정(`UExpeditionDS`)이 실행 중에 바뀌지 않으므로 한 번만 만든다. |
| 조정 | 지도 화면의 라벨·안내 문구는 WBP 위젯 트리에 적는다(층 이름이 빌 때의 `UDungeonMapInfoWdgt::FloorFallbackFormat`만 C++ 기본값). 거점 화면 문구(`FText::Format` 인자)는 각 C++ 클래스의 `EditDefaultsOnly` 기본값, 글꼴·배치·색은 WBP 위젯 트리, 지형 색·비율은 `WBP_Dungeon_MapGrid` 기본값에서 바꾼다. 던전 표시 이름은 `UDungeonDefinitionDA::GetDisplayNameSafe` 하나로 정한다. |
| 위젯 트리 생성 | 에디터 MCP `UMGToolSet`(`CreateWidgetBlueprint`·`AddWidget`·`RenameWidget`·`CompileWidgetBlueprint` 등)으로 만든다. `BindWidget` 이름이 트리에 없으면 WBP 컴파일이 실패하므로 이름을 그대로 맞춘다. |

### 장비 인스턴스와 룬 소켓 (2026-11-30, M2-2, 본문 T023·T024·수치 T025, 통합 완료)

| 항목 | 결정 |
| :--- | :--- |
| 인스턴스 | 무기 = `FWeaponInstance`(Guid, `Weapon:` ID, 등급, 영구 룬 `Rune:` ID 배열), 방어구 = `FArmorInstance`(Guid, `Armor:` ID, 등급). 저장(M2-6)에 그대로 들어가도록 에셋 포인터 없이 ID만 둔다(`Data/EquipmentData`). 거점 자산 `FTownState`에 보유 무기·방어구·무기에 끼지 않은 영구 룬(`OwnedRunes`)·장착 Id. |
| 등급 | `EEquipmentGrade` 5단계, 수치는 `FEquipmentGradeRow`(총 소켓 `MaxSockets`, 영구 칸 `PermanentSlots`, 사망 소실 확률, 표시 이름·색) 테이블 `DT_Equipment_Grade` ← `Data/Equipment/Grade.csv`. 테이블과 새 게임 지급 장비·룬은 `UEquipmentDS`(프로젝트 설정 > Game > Equipment). 값: 일반 2/1, 고급 3/1, 희귀 4/2, 영웅 5/2, 전설 6/3(총 소켓/영구 칸), 소실 0·0.15·0.3·0.5·0.7. 새 게임 지급 = 일반 망치 + 영구 룬 파쇄(`Rune:DA_Rune_Break`), 방어구·보유 룬 없음. 등급 행이 없으면 기본값(2/1)과 경고. |
| 방어구 | `UArmorDefinitionDA`(에셋 타입 `Armor`, 계열 하나 = 에셋 하나) 안에 등급별 `FArmorGradeEffect`(GE·루스 태그·배낭/안전 주머니 추가 칸). 정확한 등급 효과가 없으면 그보다 낮은 등급 중 가장 높은 것. **GE는 레벨 = 인스턴스 등급 번호(일반 1 ~ 전설 5)로 걸어**(통합 때 결정) 계열당 GE 하나가 `CT_Armor_Stat`(← `Data/Armor/Stat.csv`, 열 1~5)의 그 등급 열을 읽는다. 가죽 = `GE_Armor_Leather_Stat`(`MoveSpeed` × `Leather.MoveSpeedRatio`), 배낭 +2/+3/+4/+4/+4, 전설 안전 주머니 +1. 판금 = `GE_Armor_Plate_Stat`(`MaxHealth` + `Plate.MaxHealthBonus`, `DamageReduction` + `Plate.DamageReduction`) + `GE_Armor_Plate_FillHealth`(Instant, 늘어난 최대 체력만큼 회복해 출정 시작 체력을 가득 채움), 희귀 이상 `State.StaggerResist`. `Plate.BossShieldRatio`는 CSV에만 있고 연결 대상(보스전 시작 보호막)이 없다. 가죽 회피 쿨감·탐지 반경은 12-03에 연결(아래 "탐지 반경·물약 등급·조명탄 빛"). |
| 출정 | 거점에서 출발하면 `FExpeditionLaunch::Weapon`·`Armor`에 장착 장비 사본. 던전에서 `UEquipmentComp`(APlayerChar)가 적용: 무기 정의 → `SetEquippedWeapon`, 영구 룬 → `SetBaseRunes`, 임시 소켓 수 = `MaxSockets` − 낀 영구 룬 수 → `URuneCombatComp::SetTempRuneCapacity`, 방어구 GE·태그·칸 보너스. 출정 없이 Play하면 `bApplyTestLoadout`일 때만 테스트 장비, 아니면 캐릭터 BP 기본값 그대로(임시 소켓 제한 없음). |
| 소켓이 다 찼을 때 (사용자 결정) | 3지선다에서 고르면 `ConfirmRuneChoice`가 거절하고 화면이 교체 패널을 연다: 버릴 **임시** 룬을 골라 `ConfirmRuneChoiceReplacing`. 영구 룬은 바꿀 수 없다. 취소하면 `CancelRuneChoice` → `OnRuneChoiceResolved(Source, nullptr)`이라 성소는 사용되지 않고 남는다. 소켓이 남아 있을 때는 예전처럼 건너뛰기 없음. |
| 영구 룬 끼우기 | 거점 화면 `UTownEquipWdgt`에서 `UExpeditionSubsys::SetWeaponRune`(보유 룬 ↔ 무기 영구 칸). 장비 변경은 거점에서만(출정·정산 대기 중 거절). |
| 창 | 두 번째 무기는 `DA_Weapon_Spear` 데이터만(`DA_Weapon_Hammer` 복제, 몽타주는 망치 것을 임시로 씀). 타별 피해 0.9/0.9/1.5(T039, 처음 0.8/0.8/1.4), 판정 길이 220/220/240·반지름 45/45/55, 3타 대시 300cm·0.18초. 3타 대시는 `FWeaponComboStep::DashDistance`·`DashDuration`(UComboAttackGA가 그 타 시작 때 조준 방향으로 `ApplyRootMotionConstantForce`, 회피처럼 끝 속도 제한, 어빌리티가 끝나면 태스크도 끝). 거리 0인 타(망치 전부)는 대시하지 않는다. |
| 화면 | 던전: Tab 배낭 화면 안 `WBP_Weapon_Sockets`(무기 이름·등급, 칸 = 영구 → 임시 → 빈 칸, 칸 위젯 `WBP_Rune_SocketSlot`). 3지선다: `WBP_Rune_Choice`의 `ReplacePanel`(임시 룬 칸만, 다른 후보 고르기·취소). 거점: `WBP_Town_Screen`의 `WBP_Town_Equip`(무기·방어구 목록 `WBP_Town_EquipEntry`, 선택 무기 영구 칸, 보유 룬). |
| 나중 | 사망 시 등급별 소실·무기 소실 시 영구 룬 소실·일반 망치 자동 지급은 M2-6, 제작·판매·보관함 5탭은 M2-3. |

### 전투 잠금: 칸에 들어가면 문을 닫고 적을 스폰 (2026-11-30, 사용자 결정)

적이 칸에 들어오기 전부터 플레이어를 찾아오는 문제를 없애려고, 적은 층을 지을 때 스폰하지 않고 플레이어가 그 칸에 들어간 뒤 문을 닫고 스폰한다.

| 항목 | 결정 |
| :--- | :--- |
| 스위치 | `UDungeonDefinitionDA::bLockCellsDuringCombat`(기본 true), `DoorClass`(비우면 `ADungeonDoorAct`), `LockInsetDistance`(기본 250cm). 끄면 예전처럼 층을 지을 때 모두 스폰한다. |
| 대기 | `BuildFloor`가 `GeneratePlacements`의 적 배치를 칸별 `PendingEnemies`에 둔다(배치는 그대로 `RunSeed`로 정해진다). 적이 있는 칸의 발견물(룬 성소 등)과 표식은 `PendingRewards`에 두었다가 그 칸 잠금이 풀릴 때 스폰한다(2026-11-30 사용자 결정: 성소·표식은 전투를 끝낸 뒤 나타난다. 표식 배치는 그대로 `MapSeed`). 적이 없는 칸의 발견물은 바로 스폰. |
| 잠금 | `UDungeonSubsys::Tick` → `UpdateCombatLock`: 플레이어 칸에 대기 적이 있고 플레이어가 네 변에서 모두 `LockInsetDistance` 이상 안쪽이면(통로에서 문에 끼지 않게) `LockCombatCell` → 통로 변마다 문(경계 중앙, 금 간 벽과 같은 자리) → 대기 적 스폰 → `OnCombatLockChanged(칸, true)`. 전투 중 그 칸의 금 간 벽을 부수면 그 틈에도 문을 세운다(`SetEdge`). |
| 해제 | 매 틱 `UEnemyEncounterSubsys::GetAliveCount(현재 층, 칸)`가 0이면 `UnlockCombatCell` → 문 `OpenDoor`(BP `OnDoorOpened` 후 제거) → `OnCombatLockChanged(칸, false)`. 스폰된 적이 없으면 다음 틱에 바로 풀린다. |
| 해제 나누기·미리 보이기 (2026-12-13) | `bStaggerCombatUnlock`(기본 true)면 `UnlockCombatCell`이 1프레임: 문은 닫힌 채 새 이웃 칸 보이기(`UpdateModuleStreaming`) → 2프레임: 잠금 문·봉쇄 문 열기 → 3프레임: 전투 후 발견물·표식·보스 귀환 지점과 `OnCombatLockChanged(false)`(`TickStagedUnlock`). `bPreRevealDuringCombat`(기본 true)면 잠겨 있는 동안 열리면 보일 이웃 칸을 한 틱에 한 칸씩 미리 보이게 한다(`PreRevealLockedNeighbor`, 닫힌 문 뒤라 화면에는 안 보임). 새 칸을 화면에 올리는 렌더 비용이 전투가 끝나는 한 프레임에 몰리지 않게 한다. |
| 잠긴 동안 | `RequestFloorChange`가 거절한다(계단으로 못 나감). 긴급 귀환 부적은 쓸 수 있다(비상 탈출 아이템). |
| 층 이동 | 층을 다시 지으면 잠금 상태와 대기 적을 버리고 다시 채운다. 단 이번 출정에서 전투를 끝낸 칸(`UnlockCombatCell` 때 기록)은 적을 다시 놓지 않고 그 칸의 발견물·표식을 바로 놓으며, 사용한 발견물(룬 성소)은 사용한 상태로 되살린다(2026-11-30 사용자 요청, `UDungeonSubsys::RunFloorStates`: 층별 끝낸 칸·사용한 배치 번호 `FDungeonPlacement::PlacementIndex`. 성소는 `NotifyPlacementUsed` → 다시 지을 때 `ARuneShrineAct::RestoreUsed`). 지도 기록과 따로 두어 재출정(새 RunSeed)에는 이어지지 않는다. |

### 상호작용 안내와 월드 이름표 (2026-11-30, 사용자 요청)

| 항목 | 결정 |
| :--- | :--- |
| 상호작용 안내 | `ARAPC`가 매 틱 E로 상호작용할 대상(`FindBestInteractable`: 겹친 `IInteractIntf` 중 `CanInteract`이고 가장 가까운 것, E 입력과 같은 규칙)을 찾아 `InteractPromptClass`(`WBP_HUD_InteractPrompt`, `UInteractPromptWdgt`: 키 "E" + 이름)를 대상 위치 + `InteractPromptOffset`(기본 Z 120)을 화면에 투영한 자리에 띄운다. 대상이 바뀔 때 `IInteractIntf::GetInteractLabel`로 문구를 넣는다(비면 위젯의 `DefaultLabel` "상호작용"). 시설 화면·3지선다·교체 팝업이 떠 있으면 숨긴다. `PC_Player`·`PC_Player_Town` 모두 지정. |
| 이름 | 거점 시설 = `FacilityName`, 바닥 부산물 = `InteractLabelFormat`("{Item} ×{Count}"), 표식 = 표식 행 `DisplayName`, 룬 성소·귀환 지점 = `InteractLabel`, 계단 = `DownLabel`/`UpLabel`. 문구는 각 클래스 `EditDefaultsOnly` 기본값. 새 상호작용 액터는 `GetInteractLabel`만 덮어쓰면 된다. |
| 월드 이름표 | 맵에 글자를 둘 때 `TextRenderActor`(엔진 기본 글꼴에 한글이 없다)를 쓰지 않고 화면 공간 `UWidgetComponent` + `UWorldLabelWdgt`(`WBP_World_Label`)를 쓴다. 거점 시설은 `NameplateWidget`(Z 280)이 시작할 때 `FacilityName`을 넣는다. |

### 상호작용(E): 겹침 + 인터페이스 (2026-11-24, M1-3)

조사 키 대상은 `IInteractIntf`로 통일한다. `ARAPC`는 폰과 **겹친** 액터 중 `CanInteract`가 true인 가장 가까운 것 하나에 `Interact`를 부른다. 범위는 각 액터의 겹침 영역(표식은 `InteractSphere`)이 정한다. 룬 성소·발견물(M2)도 이 인터페이스를 구현하면 입력 코드를 고치지 않고 붙는다.

### 출정·귀환·지도 보관: 게임 인스턴스 서브시스템 (2026-11-25, M1-4)

출정 → 귀환 → 정산 → 재출정과 거점 자산은 **`UExpeditionSubsys`(게임 인스턴스 서브시스템)** 하나가 가진다. 레벨을 옮겨도 남고, 저장(M2-6) 전까지는 메모리 상태다.

| 항목 | 결정 |
| :--- | :--- |
| 상태 | 거점 자산은 `FTownState`(골드, 보관 지도 `FStoredMap[]`) 하나로 모은다. M2-6에서 `URASG`가 이 구조체를 그대로 저장한다. 지도는 `FStoredMap`(ID, 던전 소프트 참조, `FDungeonMapRecord`)이고 판매가는 저장하지 않고 볼 때마다 다시 계산한다. |
| 판매가 | `UExpeditionSubsys::EvaluateMap` = 전체 층 방문 칸 × `GoldPerVisitedCell` + 조사 표식 × `GoldPerSurveyedMark` + 부순 금 간 벽 × `GoldPerOpenedWall` + 의뢰 완료금(`FMapValuation`). 의뢰 완료금은 귀환 즉시 골드로 지급하므로(아래 "보스·의뢰") `GetQuestReward`는 항상 0이다. |
| 레벨 | 거점 레벨·출정 가능 던전·시작 골드·보관함 크기는 `UExpeditionDS`(프로젝트 설정 > Game > Expedition). 던전 레벨은 던전 정의의 `DungeonLevel`. 레벨 이름을 코드에 적지 않는다. |
| 출정 | 거점에서 출정하면 `FExpeditionLaunch`를 남기고 던전 레벨을 연다. 던전의 `ADungeonGridAct`가 이를 읽는다(`bUseExpeditionLaunch`). 진행 중인 출정이 없으면(테스트 레벨 바로 Play) 액터 설정 그대로다. |
| 재출정 | 보관 지도를 들고 가면 보관함에서 빠진다. `UDungeonSubsys::BuildDungeonWithMap`이 `MapSeed`를 지도 값으로 고정하고 `RunSeed`는 새로 정하며, 지도의 방문 칸·조사 표식·부순 벽을 기록에 미리 넣는다(부순 벽은 `bKeepOpenedWallsInMap`일 때만, 아래 결정). 사망하면 들고 간 지도도 잃는다(README 6.3). |
| 귀환 | 1층 입구 칸에 `ADungeonReturnAct`(`IInteractIntf`, 클래스는 던전 정의 `ReturnClass`). E → `FinishExpedition` → 임시 룬 비우기(`ClearRunTempRunes`) → 정산 대기(`FExpeditionResult`) → 거점 레벨. 정산 대기 중에는 판매나 보관을 골라야 다시 출정할 수 있다. |
| RoomEnter | 미리 넣은 지도 기록 때문에 방 진입 훅이 막히지 않도록, 출정마다 방당 1회 판단은 `UDungeonSubsys::RunEnteredRooms`(이번 출정)로 한다. |
| 거점 화면 | 거점은 폰 없이 `ATownPC`가 `UTownScreenWdgt`를 띄운다. 화면 구조는 위 "UI: 지형만 NativePaint, 나머지는 미리 만든 위젯 + 이벤트 갱신" 결정을 따른다(2026-11-25부터 Slate 직접 구성 대신 WBP 위젯 트리). |

### 부순 금 간 벽은 지도에 남는다 (2026-11-25, 사용자 결정, M1-4 "출정마다 다시 막힌다" 대체)

| 항목 | 결정 |
| :--- | :--- |
| 복원 | 보관 지도로 재출정하면 `BuildDungeonWithMap`이 층별 `OpenedWalls`도 이어받는다. `BuildFloor`가 그 경계를 통로로 바꾼 뒤 모듈을 지어 금 간 벽 액터가 생기지 않는다. 미리 캐시하는 다른 층 지형에도 같은 통로를 적용해 지도 화면에 열린 길로 그린다. |
| 스위치 | `UDungeonDefinitionDA::bKeepOpenedWallsInMap`(기본 true). 끄면 예전처럼 출정마다 다시 막히고, 판매가의 벽 항목은 이번 출정에서 부순 벽만 센다. |
| 판매가 | `FDungeonMapRecord::GetTotalOpenedWalls` × `GoldPerOpenedWall`(던전 정의). 경계 키(`FDungeonEdgeKey` = 칸 + 방향)는 정규화되어 있지 않아, 셀 때 남·서 변을 이웃 칸의 북·동 변으로 바꿔 같은 벽을 한 번만 센다. 옛 광산 15G: 칸 5G보다 크고(벽 하나가 여러 칸 우회를 줄이는 지름길) 표식 25G보다 작다(표식은 지도의 핵심 기록). |
| 표시 | Tab 지도 정보 패널 전체 줄에 "부순 벽" `OpenedWallsValue`, 값어치 줄에 "벽" `WallGoldValue`. 거점 정산 대기·보관 지도 문구에 `{OpenedWalls}`·`{WallGold}`. |

### 룬 후속 효과: 효과 액터 + 후속 GA + 능력치 이벤트 (2026-11-25, M2-1)

README 5장 6종의 1·2·3중첩을 **데이터 추가만으로** 표현하도록 기반을 셋으로 나눴다. 코드에 룬 이름이 없다.

| 기반 | 맡는 일 |
| :--- | :--- |
| `FRuneHookEffect` 확장 | 최초 발동 하나가 GE(`Effect`)와 효과 액터(`SpawnEffectActor`, `SpawnAt` = Owner/HookTarget) 중 하나 또는 둘 다를 낸다. 주인 태그 조건 `SourceTagRequirements` 추가. 배열 순서대로 처리한다. |
| `FRuneStackLevel` 확장 | 그 중첩 단계에 있는 동안만 주인에게 지속 GE(`GrantedEffects`)와 후속 어빌리티(`GrantedAbilities`, 레벨 = 중첩, SourceObject = 룬 정의)를 건다. 단계는 누적되지 않는다(2중첩 단계에 1중첩 것도 다시 적는다). |
| `ARuneEffectAct` 계열 (`Rune/`) | GE 하나로 안 되는 후속 처리(겹침·주기·충돌·연쇄)를 효과 액터 자신이 한다. `Burst`(한 번 터지는 원·부채꼴), `Field`(주기 장판), `Knockback`(대상 밀기 + 충돌), `Chain`(주변 대상 연쇄). 수치는 BP 기본값의 `FScalableFloat`(레벨 = 중첩, CurveTable 행). |
| `URuneFollowUpGA` | 주인 쪽 후속 효과. 엔진 `AbilityTriggers`(능력치 이벤트 등)로 발동해 자신에게 GE를 걸거나 효과 액터를 놓는다. 대기(`Delay`, 이벤트로 재시작), 발동 횟수(`MaxActivations`, 이벤트로 초기화)를 데이터로 둔다. |
| `UStatAttrSet` 능력치 이벤트 | `Event.Stat.Damaged`·`ShieldBroken`(크기 = 방어막 최고치)·`Overheal`(크기 = 넘친 양)을 자기 액터에 보낸다. 방어막이 있으면 `State.Shielded`. 회복은 메타 속성 `Healing`, 피니시 속도는 `FinisherAttackSpeed`. |
| `UStatDamageEC` | 고정 피해 `SetByCaller.Damage`를 더한다: (공격력 × 배율 + 고정) × (1 − 감소). |

**재발동 제한(AGENTS.md 3장):** 효과 액터와 후속 GA는 룬 최초 발동 훅(`Event.Rune.*`)을 보내지 않는다. 동시 개수(`MaxInstancesPerSource`), 연쇄 깊이(`FRuneEffectContext::ChainDepth` ≤ `MaxChainDepth`), 연쇄 대상 수·이미 맞은 대상(`AffectedActors`), 후속 GA 발동 횟수(`MaxActivations`)를 효과 데이터로 둔다. 화염 폭발이 적을 죽여 다시 `EnemyKill`을 부르는 연쇄는 적마다 한 번만 죽으므로 유한하다.

**6종 매핑 (Gemini 에셋 기준):**

| 룬 | 1중첩 | 2중첩 | 3중첩 |
| :--- | :--- | :--- | :--- |
| 파쇄 `Rune.Break` | ComboFinisherHit → 피해 GE(배율 CT) + 벽 파괴 GE (기존) | 같은 훅, 배율 CT 0.9 + 단계 GE `FinisherAttackSpeed` +0.25 | 2중첩 + ComboFinisherHit → `ARuneBurstAct`(부채꼴, SpawnAt Owner) 충격파 |
| 수호 `Rune.Guard` | RoomEnter → Self GE `Shield` Override = 최대 체력 × 0.1 (방은 이미 방당 1회) | + 단계 GA(트리거 `Event.Stat.ShieldBroken`) → `ARuneBurstAct`(원형, `SetByCaller.Damage` = 크기 × 1.0) | + 단계 GA(같은 트리거, Delay 8 / 재시작 `Event.Stat.Damaged` / 횟수 1 / 초기화 `Event.Rune.RoomEnter`) → Self 방어막 GE, 단계 GE(진행 중 요건 `State.Shielded`) → `State.StaggerResist` |
| 불꽃 `Rune.Fire` | BasicHit·ComboFinisherHit → 대상 화상 GE(주기 피해, `Status.Burn`) + `ARuneFieldAct` 장판 | 장판 반경·지속 CT ×1.5 | + EnemyKill(대상 조건 `Status.Burn`) → `ARuneBurstAct` 화염 폭발 (M2-4 전에는 처치 훅이 없다) |
| 돌풍 `Rune.Gust` | ComboFinisherHit → `ARuneKnockbackAct` (MaxChainDepth 0) | MaxChainDepth ≥ 1, `PawnHitEffect` 피해 | 거리 CT 증가, `WallHitDamageMultiplier` 2 |
| 벼락 `Rune.Lightning` | ComboFinisherHit → 기절 GE(`Status.Stun`, 시간 `SetByCaller.Duration` 1.5) | 시간 CT 2.2 | + ComboFinisherHit → `ARuneChainAct`(대상 2명) |
| 흡혈 `Rune.Vampire` | EnemyKill → Self 회복 GE(`Healing` = 최대 체력 × 0.08), ComboFinisherHit → × 0.02 | CT 0.14 / 0.04 | + 단계 GA(트리거 `Event.Stat.Overheal`) → Self 혈기 GE(`Status.BloodCharge`), ComboFinisherHit(주인 조건 `Status.BloodCharge`) → 추가 피해 0.4 → 혈기 제거 GE |

- 기절·넉백·경직 저항이 적 AI를 실제로 멈추는 처리는 적 AI(M2-4)가 `Status.Stun`·`Status.Knockback`·`State.StaggerResist`를 보고 한다.
- 진영: `ACombatChar::DefaultOwnedTags`에 `Team.Player`/`Team.Enemy`를 넣고, 효과 액터의 `TargetTagRequirements`로 적만 고른다. 비우면 주인 외 ASC를 가진 모든 액터가 대상이다.

### 임시 룬 3지선다: 월드 서브시스템 + 성소 발견물 (2026-11-25, M2-1)

| 항목 | 결정 |
| :--- | :--- |
| 흐름 | 요청(`URuneChoiceSubsys::RequestRuneChoice`) → 후보 추첨(`URuneChoicePoolDA::DrawChoices`) → `OnRuneChoiceRequested` → `ARAPC`가 `WBP_Rune_Choice`를 띄움 → 고르면 `ConfirmRuneChoice` → `URuneCombatComp::AddRunTempRune` → `OnRuneChoiceResolved(Source, 룬)`. 한 번에 하나만 진행한다. |
| 데이터 | 후보 풀 = `URuneChoicePoolDA`(항목별 비중, 후보 수 3, 최대 중첩 룬 제외). 던전 정의 `RuneChoicePool`이 기본이고 성소는 `OverridePool`로 바꿀 수 있다. |
| 시드 | 추첨 난수열은 `RunSeed`로 초기화한다(README 1장 "룬 성소 보상은 RunSeed"). |
| 룬 성소 | `ARuneShrineAct`(`IInteractIntf`) 발견물. `DiscoveryTable` 행으로 배치된다. 고르면 사용 처리된다. |
| 건너뛰기 없음 + 전체 리롤 (2026-11-26, 사용자 결정) | 3지선다가 열리면 반드시 하나를 고른다. 대신 "새로고침 (n/m)" 버튼으로 지금 보이는 후보를 빼고 같은 풀에서 새로 뽑는다(`URuneChoiceSubsys::RerollRuneChoice`). 횟수는 한 출정(던전 월드) 동안 성소·전투 보상이 함께 쓰고, 최대치 m은 던전 정의 `RuneChoiceRerolls`(옛 광산 기본 2). 뽑을 다른 룬이 없으면 횟수를 쓰지 않는다. |
| 전투 보상 | 칸의 적 무리를 모두 처치하면 `UEnemyEncounterSubsys`가 확률로 `RequestCombatRewardChoice(폰, Source)`를 부른다(아래 "적 기반" 결정). **옛 광산은 끔(2026-11-30 사용자 결정): `DA_Dungeon_OldMine.CombatRewardChance` = 0.** 코드와 데이터 칸은 남겨 다른 던전에서 다시 켤 수 있다. 임시 룬은 룬 성소로만 얻는다. |
| 소켓 | 무기 소켓 수 제한은 M2-2에서 `ConfirmRuneChoice`에 더한다. 지금은 제한 없이 더한다. |

### 적 기반·피격 반응·AI (2026-11-26, M2-4, 피격 연출은 사용자 결정)

| 항목 | 결정 |
| :--- | :--- |
| 적 한 종 | `AEnemyChar`를 상속한 BP 하나(`BP_Enemy<이름>Char`). 능력치 `InitStatsTable`, 공격 `StartupAbilities`(= `UEnemyAttackGA` 계열 BP), 패시브 `StartupEffects`, 진영 `DefaultOwnedTags` = `Team.Enemy`, 피격 반응 `HitReactComp` 설정, AI(`BehaviorTree`·`DetectRadius`·`LoseTargetRadius`·`AttackRange`·`bRequireLineOfSight`), 드롭 `DropTable`(`FEnemyDropRow`). 따로 적 정의 DA를 두지 않는다(BP 하나가 데이터 묶음이고, 던전 `EnemyTable` 행이 그 BP를 가리킨다). 코드에 적 이름이 없다. **수치는 데이터 테이블(2026-11-26 사용자 결정):** 적 BP의 `EnemyData`(`FEnemyDataRow` 행 핸들)가 던전별 테이블(`DT_Dungeon_<던전>_EnemyData` ← `Content/RA/Data/<번호>_<던전>/EnemyData.csv`, 행 = 적 이름)을 가리키면 BeginPlay에서 능력치·AI 거리·피격 반응을, 공격 GA가 활성화마다 공격 수치(준비·전후 딜레이·쿨다운·뒷걸음·모션 지연·돌진·근접·투사체)를 그 행으로 덮어쓴다. 행은 항상 클래스 기본 객체의 핸들에서 읽는다(레벨 인스턴스의 예전 값 무시). 에셋 연결(메시·BT·공격 GA 클래스·드롭 테이블·공격 모션)은 BP에 둔다. 공격 경로 표시(2026-11-26 사용자 결정, 뒷걸음 적·원거리 적 공통): 적이 움직임을 멈추고 공격하기 직전(뒷걸음이 있으면 뒷걸음이 끝날 때, 없으면 활성화 순간) 목표의 지금 위치로 조준을 고정하고, 공격 GA의 `TelegraphClass`(`BP_EnemyTelegraphAct`)를 `UEnemyTelegraphSubsys`가 그 자리에 스폰한다. 적에게 붙이지 않아 표시가 나온 뒤 적이 움직여도 범위는 남는다(`GetTelegraphShape`: 돌진 = 고정 순간 목표 거리 + `ChargeOvershoot` 띠이고 돌진은 이 길이 그대로 간다, 근접 = 스윕 범위, 투사체 = 비행 거리 줄). |
| 적 공격 | `UEnemyAttackGA`(abstract): 애님 노티파이 없이 시간(`WindupTime`·`RecoveryTime`·`Cooldown`)으로 판정해 적 애니메이션이 없어도 동작한다. 몽타주는 연출용. 파생: `UEnemyMeleeGA`(구 스윕), `UEnemyChargeGA`(직선 돌진, 접촉 판정), `UEnemyProjectileGA` + `AEnemyProjectileAct`(직선 투사체). 맞힌 대상에 피해 GE(`SetByCaller.DamageMultiplier`) + `TargetEffects`(감속 등), 자신에게 `SelfEffectsOnHit`(박쥐 회복 등). 진행 중 `Ability.EnemyAttack`. 플레이어 `UComboAttackGA`는 입력 예약·애님 노티파이에 묶여 있어 적은 쓰지 않는다. 공격 모션은 GA의 `Attack Animation`(몽타주 또는 시퀀스, 시퀀스는 `AttackAnimSlot` 동적 몽타주)·`AttackAnimDelay`·`AttackAnimPlayRate`로 판정 시각에 맞춘다(몽타주 에셋 없이 시퀀스로 가능, 2026-11-26). 광산 5종은 엔진 `MM_Attack_01~03`. 모든 적 공격은 준비 동안 뒤로 물러날 수 있다(`WindupBackstepDistance`·`MinAttackStartDistance`·`MaxWindupBackstep`: 돌진형은 너무 가까이서 돌진하지 않게, 원거리형은 붙은 플레이어에게서 떨어진 뒤 쏘게, 2026-11-26 사용자 결정). |
| 피격 반응(공용) | `UHitReactComp`(ACombatChar 기본 서브오브젝트). `Event.Stat.Damaged`에 반응: 몽타주 → 경직 `State.Staggered`(`StaggerDuration`, `CancelAbilityTags` 취소) → 공격자 반대 방향 밀림(`PushDistance`/`PushDuration`) → 히트 스톱 → 무적 `State.Invincible`(`InvincibleDuration`) + 메시 깜빡임(`BlinkInterval`). 수치는 BP 기본값, 기본은 모두 0(반응 없음). 적은 경직·밀림·몽타주, 플레이어는 몽타주·히트 스톱·무적·깜빡임을 켠다(같은 컴포넌트, 데이터만 다름). |
| 룬과의 관계 | `State.StaggerResist`(수호 3중첩 등) = 슈퍼 아머: 몽타주·경직·밀림 생략, 히트 스톱·무적은 그대로(`SuperArmorTags`). `Status.Knockback`(돌풍) 중에는 밀림만 생략(`SkipPushTags`). `Status.Stun`(벼락)은 적 AI 정지 태그(`ActionBlockedTags`)라 경직과 같이 행동을 멈추고, 피격 반응은 그대로 한다. 화상 같은 지속 피해는 GE 에셋 태그 `Effect.Hit.NoReact`로 반응하지 않는다(`UStatAttrSet`이 `Event.Stat.Damaged`의 `InstigatorTags`에 피해 GE 에셋 태그를 넣는다). |
| 무적 | `State.Invincible` 태그. `UStatDamageEC`가 `State.Dodging`과 같은 방식으로 피해 0. 피해 0이면 `Event.Stat.Damaged`가 오지 않아 반응도 없다. |
| 히트 스톱 | 전역 시간 배율(`UHitStopSubsys::RequestHitStop`, 실제 시간 티커로 복구). 싱글 플레이라 화면 전체가 멈추는 쪽이 분명하고, 캐릭터별 `CustomTimeDilation`은 효과 액터·타이머와 어긋난다. 겹치면 배율은 낮은 쪽, 끝은 늦은 쪽. |
| 깜빡임 | GameplayCue 대신 `UHitReactComp`가 메시 가시성을 토글한다. 에셋이 필요 없고 수치가 컴포넌트에 있다. 이펙트·소리는 `OnHitReacted`(델리게이트·BP 이벤트)에서 붙인다. |
| 적 행동 정지 | `AEnemyChar::ActionBlockedTags`(기본 `State.Staggered`·`Status.Stun`·`Status.Knockback`·`State.Dead`) 중 하나가 붙으면 `Ability.EnemyAttack` 취소 + 이동 정지. 공격 GA의 `ActivationBlockedTags`도 같다. BT는 서비스가 쓰는 `CanAct` 키(블랙보드 데코레이터 Observer Aborts)로 행동 가지를 끊는다. |
| 처치 훅·마지막 공격자 | `ACombatChar`가 메타 속성 `Damage` 변경 콜백에서(피해가 방어막을 넘고 아직 살아 있을 때) `GEModData` 스펙 컨텍스트의 `OriginalInstigator`를 `LastDamageInstigator`로 기록한다(`HandleDeath`보다 먼저). `Health` 변경은 `PostGameplayEffectExecute` 안의 `SetHealth`에서 일어나 `GEModData`가 비어 있으므로 그 콜백에서는 기록할 수 없다(T014 통합 때 엔진 소스로 확인). 룬 효과 액터·지속 피해도 주인 ASC로 GE를 걸어 Instigator = 룬 주인이다. `AEnemyChar::HandleDeath`가 그 액터에 `Event.Rune.EnemyKill`(Instigator = 킬러, Target = 적)을 보낸다. |
| 팀 필터 | `RACombat::IsValidAttackTarget`(`GAS/RACombatUtils`): 같은 `Team.*` 태그를 가진 대상과 죽은 대상을 뺀다. 진영 태그가 없는 대상(금 간 벽·허수아비)은 누구에게나 맞는다. `UComboAttackGA::bIgnoreSameTeam`(기본 true)과 적 공격 GA·투사체가 같은 함수를 쓴다. 룬 효과 액터는 기존대로 `TargetTagRequirements`. |
| AI | **BehaviorTree**. BT 노드 접미사(BTT·BTD·BTS)가 규칙에 이미 있고, 에디터 MCP BehaviorTree 도구는 조회 전용이라 블랙보드·BT는 에디터에서 손으로 만들고 MCP로 노드 구성을 확인한다(T017). StateTree는 C++ 노드 규칙·MCP 검증이 없어 쓰지 않는다. `AEnemyAIC`가 폰의 `BehaviorTree`를 실행한다. 공용 노드: `UEnemyTargetBTS`(목표 감지·거리·`CanAct`·바라보기), `UEnemyAttackBTT`(공격 GA 활성화 후 종료 대기), `UEnemyRepositionBTT`(둘레 돌기 / 거리 유지 지점 → 표준 MoveTo). 블랙보드 `BB_Enemy` 키: `TargetActor`(Object/Actor)·`TargetDistance`(Float)·`InAttackRange`(Bool)·`CanAct`(Bool)·`IsAttacking`(Bool)·`MoveLocation`(Vector). |
| 내비게이션 | 모듈을 런타임에 스폰하므로 동적 내비메시(`DefaultEngine.ini` `[/Script/NavigationSystem.RecastNavMesh] RuntimeGeneration=Dynamic`, 이미 설정됨) + 던전 레벨·테스트 레벨에 격자 전체(층이 같은 원점에 지어진다)를 덮는 `NavMeshBoundsVolume` 하나. 모듈 바닥·벽(엔진 큐브)이 내비에 영향을 준다. |
| 칸 정리와 전투 보상 | `UEnemyEncounterSubsys`(월드 서브시스템): 적이 `BeginPlay`에서 (현재 층, 칸)으로 등록하고, 죽으면 빠진다. 칸의 마지막 적이 죽으면 `OnEncounterCleared` → 던전 정의 `CombatRewardChance`(기본 0.5, 옛 광산은 0으로 끔 — 2026-11-30 사용자 결정, `bCombatRewardRoomsOnly`) 확률로 `RequestCombatRewardChoice`. 칸마다 출정당 한 번만 판정, 난수열은 `RunSeed`. 다른 3지선다가 열려 있으면 대기했다가 닫힌 뒤 연다. 층 이동으로 사라진 적은 정리로 치지 않는다. |
| 부산물 드롭 | `FEnemyDropRow`(아이템 `FPrimaryAssetId`, 확률, 개수) 테이블 → 사망 시 `ALootDropAct`(`Item/`) 스폰. 획득·배낭 연결은 M2-5. 드롭 난수는 시드와 무관(FMath). |

**광산 일반 적 5종 (README 7.1.1) — 데이터와 고유 동작**

| 적 | 행동 | 데이터로 하는 것 | 고유 코드 |
| :--- | :--- | :--- | :--- |
| 광산 슬라임 (`MineWorm`) | 웅크린 뒤 직선 돌진 | `UEnemyChargeGA` BP(`WindupTime` 웅크림, 거리·속도), BT 추적형 | 없음 |
| 철갑 개미 (`OreBeetle`) | 느린 접근, 평소 받는 피해 −50%, 3타 피니시에 맞으면 껍질이 깨져 감소 사라짐 | 낮은 `MoveSpeed`, `StartupEffects` = 껍질 GE(Infinite, `DamageReduction` +CT 값), `UEnemyReactGA` BP(트리거 `Event.Hit.Finisher` → 껍질 제거 GE, 1회), `UEnemyMeleeGA` BP | `Event.Hit.Finisher`(UComboAttackGA가 보냄)·`UEnemyReactGA` — 범용으로 만들어 이름 참조 없음 |
| 동굴 날벌레 (`MineBat`) | 직선 돌진, 플레이어를 때리면 체력 1 회복 | `UEnemyChargeGA` BP(`WindupTime` 0에 가깝게) + `SelfEffectsOnHit` = 회복 GE(`Healing`, `SetByCaller.Magnitude` 1) | 없음 |
| 광산 거미 | 플레이어 주변을 돌다가 몸통 박치기 | BT 둘레형(`UEnemyRepositionBTT` Orbit → MoveTo → 사거리면 공격), 짧은 `UEnemyChargeGA` | 없음 |
| 거미줄 거미 | 거리 유지, 직선 거미줄, 맞으면 2초 감속 | BT 원거리형(`UEnemyRepositionBTT` KeepDistance), `UEnemyProjectileGA` BP + `BP_Enemy_WebSpider_Web`(`AEnemyProjectileAct`), `TargetEffects` = 감속 GE(`Status.Slow`, `MoveSpeed` 곱, `SetByCaller.Duration` 2) | 없음 |

### 탐사 배낭·아이템 (2026-11-26, M2-5)

| 항목 | 결정 |
| :--- | :--- |
| 아이템 정의 | 아이템 하나 = `UItemDefinitionDA` 에셋 하나(`DA_Item_<이름>`, 에셋 타입 `Item`). 분류(`EItemCategory`: 부산물·재료·소비·제작서), 칸당 `MaxStack`, 출정당 `MaxPerExpedition`(조명탄·부적 1), `SellPrice`·`BuyPrice`, `QuickSlot`(1~3), `UseAbility`. 코드에 아이템 이름이 없다. 무기·방어구는 등급·소켓 인스턴스 값이 있어 따로 둔다(M2-2). |
| 아이템 참조 | 배낭·드롭·준비물은 `FItemStack`(`FPrimaryAssetId` + 개수)로 저장한다. 저장(M2-6)에 에셋 포인터 없이 그대로 들어간다. 정의는 `UItemDefinitionDA::Resolve`(에셋 매니저 경로 → 동기 로드). 드롭 테이블 ID = `Item:DA_Item_<이름>`. |
| 배낭 | `UInventoryComp`(`APlayerChar` 기본 서브오브젝트): 배낭 칸(기본 6) + 안전 주머니 칸(기본 1), 방어구 보너스 `SetSlotBonus`(M2-2). 같은 아이템은 `MaxStack`까지 한 칸. 주운 아이템은 배낭에만 자동으로 들어가고 안전 주머니로는 직접 옮긴다(README 6.1·6.3). 출정 동안만 쓰고, 레벨을 옮길 때 `GetSnapshot`을 `UExpeditionSubsys`가 받는다. |
| 획득 | `ALootDropAct` 범위 안에서 E(`IInteractIntf`)로 줍는다(2026-11-26 사용자 결정, 밟아도 자동으로 줍지 않는다). 가득 차면 `OnPickupBlocked` → `ARAPC`가 교체 팝업(`UInventoryReplaceWdgt`)을 띄운다. 취소하면 바닥에 남고 다시 E로 주울 수 있다. |
| 정리(드래그 앤 드롭) | 2026-11-26 사용자 결정(README 6.1 갱신). 배낭 칸(`UInventorySlotWdgt`, 버튼 없이 칸이 마우스를 직접 받음)을 끌면 `UInventorySlotDDO`(끈 칸의 구역·번호). 다른 칸에 놓으면 `MoveSlot`(배낭 ↔ 안전 주머니 포함), 지도 위 버리기 구역(`UInventoryDiscardZoneWdgt`, `WBP_Dungeon_Map`의 지도 Overlay에 덮음)에 놓으면 `DiscardSlot`(바닥에 떨어뜨리지 않고 즉시 파기). 그 밖에 놓으면 취소. 교체 팝업의 칸은 끌 수 없다. |
| 소비템 | 퀵슬롯 `1`·`2`·`3`(`ARAPC::QuickSlotActions`) → `UseQuickSlot`(퀵슬롯 구역의 그 칸, 아래 "퀵슬롯") 또는 배낭 화면 [사용] → 아이템 정의의 `UseAbility`(`UItemUseGA` 계열 BP)를 SourceObject = 정의로 부여·활성화. **1개를 먼저 빼고 활성화**하고 실패하면 되돌린다(귀환 부적이 활성화 안에서 스냅샷을 찍기 때문). 쓸 수 없는 상황(던전이 아님 등)은 `CanActivateAbility`가 막는다. 회복 물약 = `UItemEffectGA`(자기 GE), 귀환 부적 = `UItemReturnGA`(`FinishExpedition(폰, true)`, 일반 귀환과 같은 보존), 조명탄 = `UItemFlareGA`(`UDungeonSubsys::RevealCells` → 지도에 흐리게, 판매가에는 안 들어감). |
| 출정·귀환 | 들고 가는 인벤토리 `FExpeditionLaunch::Inventory`(거점 인벤토리 사본, 2026-12-07부터 아래 "거점 인벤토리 = 탐사 배낭") → 던전의 `UInventoryComp::BeginPlay`가 칸 그대로 넣는다. 귀환하면 `FExpeditionResult::Inventory`에 기록만 하고, 부산물 자동 판매·거점 자산 이동·사망 시 안전 주머니 보존은 M2-6. |
| 배낭 화면 | Tab 지도 오른쪽 `UBackpackWdgt`가 `OnInventoryChanged`에서만 갱신한다(칸 = `UInventorySlotWdgt`, 다시 쓴다). 칸 클릭 = 선택 → [버리기]·[주머니 ↔ 배낭] 버튼. [사용] 버튼은 쓸 수 있는 소모품이면 어느 칸에서든 보인다(2026-11-30 사용자 결정, 이전에는 퀵슬롯 번호가 없는 소비템만). 옮기기·버리기는 드래그 앤 드롭으로도 한다. 지도 화면은 자신은 `SelfHitTestInvisible`이라 배낭만 클릭을 받고, 지도가 떠 있는 동안 공격 입력은 무시한다(게임은 멈추지 않는다). 교체 팝업은 3지선다처럼 게임을 멈춘다(`bPauseWhileReplace`). |
| 퀵슬롯 (2026-11-30 사용자 결정) | 인벤토리에 세 번째 구역 `EInventorySection::QuickSlot`(`UInventoryComp::QuickSlotCount` 3칸). 쓸 수 있는 소모품만 놓이고(`MoveSlot`이 막는다) 어느 소모품이든 어느 칸에나 둔다 — 키 1·2·3은 그 칸을 `UseSlot`한다. 지정은 Tab 배낭 화면의 퀵슬롯 줄(`QuickSlotContainer`)에 끌어다 놓기. 줍기는 퀵슬롯의 같은 아이템 칸에 먼저 쌓고 배낭으로(빈 퀵슬롯에는 자동으로 넣지 않는다). 기본 HUD 오른쪽 아래에 `UQuickSlotBarWdgt`(`WBP_HUD_QuickSlotBar`)가 늘 보인다. 칸 위젯 `KeyText`에 번호. 사망 시에는 배낭처럼 잃는다(M2-6 정산에서 `FInventorySnapshot::QuickSlots`). |
| 교체 (2026-11-30 사용자 결정) | 배낭이 가득 차 교체 팝업에서 칸을 고르면 그 칸 아이템을 **파기하지 않고** 주운 드롭 자리에 같은 드롭 클래스로 떨어뜨린 뒤 새 아이템을 넣는다(`ReplaceWithDrop`). 직접 버리기(버리기 구역·[버리기])는 그대로 즉시 파기. |

---

### 거점 경제: 걸어 다니는 거점 + 시설 상호작용 (2026-11-30, M2-3, 사용자 결정)

M1-4의 거점(폰 없는 UI 전용 화면 `UTownScreenWdgt`)을 **걸어 다니는 거점 레벨**로 바꾼다. 거점 안의 NPC·물건(시설)에 E를 누르면 그 시설 화면이 뜬다. 구조 #43, 본문 T026~T028·수치 T029·에셋은 `feat-town-economy-integrate`에서 통합(테스트 016).

| 항목 | 결정 |
| :--- | :--- |
| 거점 레벨 | 플레이어는 던전과 같은 `BP_PlayerChar`로 이동·상호작용(E)만 한다. 거점 PC BP(`ARAPC` 자식)는 `bCombatInputEnabled` = false(공격·회피·퀵슬롯 무시). M3-2부터 훈련장 볼륨(`ATrainingZoneVol`) 안에서만 `SetCombatInputEnabled(true)`로 켜고, Tab(거점 간이 지도·배낭)은 늘 열린다. `HUDWidgetClasses` = `WBP_Town_HUD`(`UTownHUDWdgt`: 골드 + 정산 대기 지도 판매/보관). M1-4 `ATownPC`·`UTownScreenWdgt`는 테스트 006~008용으로 남긴다. |
| 시설 | `ATownFacilityAct`(`IInteractIntf`) 하나를 상속한 BP(`BP_TownFacilityAct_<시설>`, `Content/RA/Town/Facility/`)가 `ScreenClass`(`UTownFacilityWdgt` 계열 WBP)와 `FacilityData`(상점이면 `UShopDefinitionDA`)만 다르다. E → `ARAPC::OpenFacilityScreen` → 화면 `SetFacility` → `OnFacilitySet`·`RefreshFacility`. 닫기 버튼·Esc → `CloseFacilityScreen`. 떠 있는 동안 이동·전투·조사·지도 입력 무시, 게임은 멈추지 않는다(`bPauseWhileFacility`). 시설: 창고(`UTownStorageWdgt`)·대장간(`UTownForgeWdgt`)·상점(`UTownShopWdgt`)·출정(`UTownDepartWdgt`). |
| 상태 | 거점 자산은 계속 `FTownState` 하나(M2-6 저장이 그대로 쓴다): 추가 `TownItems`(보관함 아이템, 한 줄 = 한 아이템, 스택 한도 없음)·`UnlockedRecipes`·`UnlockedRunes`·`ShopSpent`(상점 ID → 누적 지출)·`PreparedLoadout`(출정 준비 칸). 모두 ID 기반. |
| 경제 API | `UTownSubsys`(게임 인스턴스 서브시스템, `UExpeditionSubsys` 의존)가 `UExpeditionSubsys::GetMutableTownState`로 고치고 `NotifyTownStateChanged`(= `OnTownStateChanged`)를 부른다. 바꾸는 함수는 `CanUseTown`(= `CanDepart`: 출정 중·정산 대기 아님)일 때만. 화면은 모두 `OnTownStateChanged`에서만 갱신한다. |
| 창고 5탭 | README 6.1 `[무기][방어구][룬][재료·부산물][지도]`. `UTownStorageWdgt`의 `TabSwitcher` 자식: 무기 = `WBP_Town_Equip`(`UTownEquipWdgt`, 장착·영구 룬), 방어구 = `UTownEquipWdgt`의 ArmorList만 있는 WBP(M2-3부터 그 클래스 위젯은 모두 선택 바인딩), 룬 = `UTownStorageRuneWdgt`(보유·해금 룬), 재료·부산물 = `UTownItemGridWdgt`(보기), 지도 = `UTownStoredMapListWdgt`(판매·이 지도로 출정). 장비·아이템 판매는 상점에서. |
| 부산물 | **자동 판매하지 않는다**(README 6.2·6.3 갱신). 귀환하면 창고 `TownItems`에 쌓이고 상점 판매 탭에서 `SellPrice`로 판다. 판매 골드는 누적 지출에 들어가지 않는다. 귀환 정산이 `AddTownItems`를 부르는 것은 M2-6. |
| 제작서 | 던전에서는 아이템(분류 `Recipe`, 안전 주머니로 지킬 수 있다). 거점 보관함에 들어오는 순간(`UTownSubsys::AddTownItems`) 정의의 `UnlockRecipes` 중 잠긴 것이 있으면 해금하고 한 장을 소비한다. 모두 해금돼 있으면 보통 아이템으로 쌓여 판다. |
| 제작식 | `URecipeDefinitionDA`(에셋 타입 `Recipe`, `DA_Recipe_<결과>_<등급>`): 결과 종류(무기·방어구·룬)·결과 ID·등급·골드·재료(`FItemStack`, 보관함에서 뺀다)·`bUnlockedByDefault`. 보이는 조건 = 해금, 룬 결과는 그 룬도 `UnlockedRunes`에 있어야 제작(README 5장, 시작 해금 = `UTownDS::StartingUnlockedRunes` 파쇄). 만든 무기는 영구 룬 칸이 빈 채로 `OwnedWeapons`에, 장착은 바꾸지 않는다. |
| 상점 | `UShopDefinitionDA`(에셋 타입 `Shop`): 진열 `Entries`(아이템 ID + `RequiredSpent`), 가격은 아이템 `BuyPrice`. **그 상점 누적 지출(`ShopSpent`)이 `RequiredSpent` 이상인 줄만 살 수 있다**(사용자 결정: 거래를 많이 할수록 물품이 늘어난다, 잠긴 줄은 조건과 함께 보인다). 산 것은 보관함으로. 판매: `bBuysItems`면 보관함 아이템(SellPrice), `bBuysEquipment`면 장착하지 않은 무기·방어구·보유 영구 룬. |
| 장비 판매가 | `FloorToInt(제작가 × UTownDS::EquipmentSellRatio)`(0.45, README 6.2 40~50%). 제작가 = 같은 결과(종류·ID·등급)의 제작식 `GetCraftValue`(골드 + 재료 `BuyPrice` × 개수). 제작식이 없는 장비는 팔 수 없다. 무기를 팔면 낀 영구 룬은 보유 룬으로 돌아간다. |
| 출정 준비물 | 출정 화면에서 보관함 소비템을 준비 칸으로 옮긴다(`PrepareLoadoutItem`/`UnprepareLoadoutSlot`). 칸 수 = `UTownDS::LoadoutBaseSlots`(6) + 장착 방어구 `BackpackSlotBonus`, 칸당 `MaxStack`, 합계 `MaxPerExpedition`. 출정하면 `PreparedLoadout` → `FExpeditionLaunch::Loadout`(던전 배낭에 들어간다) → 비움. **2026-12-07 대체:** 아래 "거점 인벤토리 = 탐사 배낭". 방어구를 바꿔 칸 수가 줄면 `UTownSubsys`가 `OnTownStateChanged`에서 넘친 뒤 칸부터 보관함으로 되돌린다. 사망하면 들고 간 것만 잃는다(M2-6). |
| 수치 위치 | 판매 비율·준비 칸·시작 해금 룬·시험 아이템 = `UTownDS`(프로젝트 설정 > Game > Town). 시험 아이템은 새 게임 때 `UTownSubsys::Initialize`가 `AddTownItems`로 넣어 제작서 해금까지 같은 경로로 시험한다. 가격 = 아이템 DA, 진열 = 상점 DA, 제작 비용 = 제작식 DA. |

### 귀환·구출 정산과 저장 (2026-12-02, M2-6, 사용자 결정, 구조 #45, 본문 T030·T031·수치 T032, 통합 `feat-m2-6-integrate`)

| 항목 | 결정 |
| :--- | :--- |
| 정산 위치 | 무사 귀환·긴급 귀환 부적·구출 사망 모두 `UExpeditionSubsys::FinishExpedition`에서 **곧바로** 정산한다(거점에서 따로 고르는 것은 지도 판매/보관뿐). 폰에서 배낭 스냅샷·임시 룬 ID·들고 간 장비 사본을 먼저 모으고 → 임시 룬 비우기 → `PendingResult`(생존) 또는 지도 소실(사망) → `ActiveLaunch` 비우기 → `SettleReturn`/`SettleRescue` → 거점 레벨. |
| 무사 귀환 | 배낭 + 안전 주머니 + 퀵슬롯 전부 `UTownSubsys::AddTownItems`(제작서는 들어오며 해금). 부산물은 자동 판매하지 않는다(M2-3 결정 그대로). 귀환 순간 임시 소켓에 끼고 있던 룬으로 해금률을 쌓는다. |
| 룬 해금률 (사용자 결정) | **귀환 때 끼고 있던 임시 룬, 개수만큼**: 같은 룬 2개면 증가량 × 2. 증가량 = `FRuneUnlockRow::ProgressPerReturn`(테이블 `UTownDS::RuneUnlockTable` = `DT_Rune_Unlock` ← `Data/Rune/Unlock.csv`, 행 이름 = 룬 에셋 이름). 누적은 `FTownState::RuneUnlockProgress`(룬 ID → 0~1), 1에 닿으면 `UnlockRune` 후 키 삭제. 사망하면 쌓지 않는다. 증가량 0인 룬은 귀환으로 해금되지 않는다(의뢰 보상 전용). 표시(사용자 요청 12-02): 대장간 룬 제작식이 룬 미해금으로 막히면 `UTownRecipeEntryWdgt`가 `ReasonTexts[RuneLocked]`에 `{Percent}`(지금 해금률)·`{PerReturn}`(룬 하나당 증가량 %)를 넣는다(`WBP_Town_RecipeEntry` 기본값 "룬 미해금 — 제작법 해금률 {Percent}% (…+{PerReturn}%)"). |
| 구출 사망 (README 6.3) | 안전 주머니만 창고로(100%), 배낭·퀵슬롯·이번 지도(들고 간 보관 지도 포함) 소실. 장착 무기·방어구는 **각각** `FEquipmentGradeRow::LossChance`로 판정(`FMath::FRand`, 시드와 무관 — 드롭과 같은 방식, 결과는 즉시 저장되어 되돌릴 수 없다). 무기를 잃으면 낀 영구 룬도 함께 사라지고 남은 첫 무기를 장착, 방어구를 잃으면 맨몸. 보유 무기가 0개면 `UEquipmentDS::RescueWeapon`(일반 망치, 영구 칸 빈 채로) 지급·장착. 거점 자산·해금 기록·해금률은 그대로. |
| 사망 흐름 (사용자 결정) | 체력 0 → `APlayerChar::HandleDeath`: 어빌리티 취소·이동 정지 → `ARAPC::HandlePawnDied`(지도·팝업·3지선다 닫기, 일시정지 해제, 모든 입력 무시, `DeathNoticeClass` 안내) → BP `OnPlayerDied` → `UExpeditionDS::RescueDelay`(기본 3초) 뒤 `FinishExpedition(폰, false)`. 사망 화면 버튼은 없다. |
| 결과창 (사용자 결정) | 정산 결과 `FExpeditionReport`(회수·소실 아이템, 해금된 제작식 수, 룬 해금률 변화, 지도 소실, 잃은 무기·방어구, 망치 지급)를 `UExpeditionSubsys::LastReport`에 두고, 거점 PC(`PC_Player_Town.ReportWidgetClass` = `WBP_Town_Report`, `UExpeditionReportWdgt`)가 BeginPlay에 한 번 띄운다. 닫으면 `ClearLastReport`. 저장하지 않는다. 시설 화면처럼 떠 있는 동안 이동·조사 입력을 무시한다. |
| 저장 (사용자 결정) | 슬롯 1개(`UExpeditionDS::SaveSlotName`). `URASG` = `SaveVersion` + `FTownState` + 정산 대기 지도(`FExpeditionResult`). `USaveSubsys`(게임 인스턴스 서브시스템)가 시작할 때 있으면 불러오고(`RestoreSavedState`), 없으면 새 게임 상태를 저장한다. **출정 중이 아닐 때 `OnTownStateChanged`마다** 그 순간 상태를 복사해 다음 틱에 한 번 쓴다(정산 중 여러 번 바뀌어도 파일은 한 번). 출정 중에는 저장하지 않아 탐사 중 강제 종료하면 출발 직전 상태로 재개한다(README 7.3). 진행 중 출정·결과창은 저장하지 않는다. |
| 에디터 | PIE는 `UExpeditionDS::bUseSaveInEditor`(기본 false)일 때만 불러오고 쓴다 — 기존 테스트 레벨이 매번 새 게임으로 시작한다. 콘솔 `RA.SaveDelete`(슬롯 삭제)·`RA.SaveNow`(Shipping 제외). 저장 파일 = `RA/Saved/SaveGames/RA_Save.sav`. 타이틀 화면(새 게임/이어하기)은 나중. |
| 시험 지급 (사용자 결정) | 저장이 생기면 새 게임 지급은 한 번만 일어나 저장에 남는다. `UTownDS::bGrantTestItems`·`UEquipmentDS::bGrantTestEquipment`는 M2-6 통합 때 둘 다 false로 끈다(설정 칸·코드는 남김). |

### 보스·의뢰 (2026-12-02, M3-1, 사용자 결정, 구조 #48, 본문 T033·T034·수치 T035, 통합 `feat-m3-1-integrate`)

| 항목 | 결정 |
| :--- | :--- |
| 의뢰 정의 | 의뢰 하나 = `UQuestDefinitionDA` 에셋 하나(에셋 타입 `Quest`, `DA_Quest_<이름>`). 던전, 선행 의뢰, 조건(`RequiredMarks` = 표식 행 이름, `RequiredKills` = 적 클래스), 보상(`RewardGold` 의뢰 완료금, `RewardItems` 창고로, `RewardRunes` 영구 해금), 완료 화면 문구(`CompletionTitle`·`CompletionMessage`). 수락 단계 없이 선행 의뢰를 끝내면 진행 중. 코드에 의뢰·던전·적 이름이 없다. |
| 진행·완료 | `UQuestSubsys`(게임 인스턴스). 조건은 그 던전에서 **무사 귀환**할 때 판정: 표식 = 이번 지도 기록(들고 간 보관 지도 기록 포함, 모든 층, `UDungeonSubsys::GetSurveyedMarkRowNames`), 처치 = 이번 출정 처치 수(`UEnemyEncounterSubsys::GetRunKillCount`, 클래스·자식 클래스). `UExpeditionSubsys::FinishExpedition`이 `SettleReturn` 뒤 `CompleteQuestsOnReturn` → `FTownState::CompletedQuests`(저장)·골드·결과 `FExpeditionReport`의 의뢰 칸. 사망하면 완료하지 않는다. |
| 의뢰 완료금 (2026-12-02 사용자 결정) | 귀환 즉시 `FTownState::Gold`에 더한다(`CompleteQuestsOnReturn`). 처음에는 지도 판매가에 넣었으나 지도를 보관하면 받지 못해 바꿨다. `UExpeditionSubsys::GetQuestReward`는 0, `FMapValuation::QuestReward`는 남겨 두었다. 의뢰는 일회용이라 완료금도 한 번. |
| 옛 광산 의뢰 (2026-12-02 사용자 결정) | 둘로 나눴다: `DA_Quest_OldMine_Survey`(경계석 기록 → 일반 창 제작서) → `DA_Quest_OldMine_Boss`(선행 = Survey, 거대 거미 처치 → 완료금 200G, MVP 완료 화면). 귀환 시작 때 진행 중인 의뢰만 판정하므로 1-2는 1-1을 끝낸 다음 출정부터 완료할 수 있다. |
| 의뢰 UI (사용자 결정) | 출정 게시판 = `UTownQuestBoardWdgt`·`UTownQuestEntryWdgt`(조건·보상·완료 표시), 던전 = `UQuestTrackerWdgt`(조건 줄 n/m, 다 채우면 "귀환하면 완료")를 **Tab 지도 화면**(`WBP_Dungeon_Map` 지도 정보 아래 `QuestTracker`)에 둔다(2026-12-02 사용자 요청, 처음 넣은 상시 HUD `WBP_HUD_QuestTracker`는 지웠다. 지도가 열릴 때 `NativeConstruct`가 구독·갱신), 결과창 의뢰 구역(`UExpeditionReportWdgt` `QuestSection`), 결과창을 닫으면 `CompletionTitle`이 있는 의뢰에 한해 완료 화면 `UQuestCompleteWdgt`(MVP 완료, `ARAPC::QuestCompleteWidgetClass`). |
| 보스 배치 | 층 정의 `FDungeonFloorDef::BossClass`(보스층). `GenerateLayout`이 입구·계단을 뺀 칸 중 입구에서 가장 먼 칸을 `FDungeonLayout::BossCoord`로 정하고(난수 없음), `GeneratePlacements`가 그 칸 중심에 보스 배치를 **맨 뒤에** 더한다(다른 배치 번호·난수 순서 유지). 전투 잠금으로 칸에 들어가면 문을 닫고 스폰된다. 보스는 매 출정 다시 나온다(희귀 제작서 파밍). |
| 보스방 귀환 (사용자 결정) | `bReturnPointAfterBoss`(기본 true)면 보스 칸 전투 잠금이 풀릴 때(`UnlockCombatCell`) 그 칸에 귀환 지점(`ReturnClass`)을 놓는다. 같은 출정에서 층을 다시 지으면 끝낸 보스 칸이면 바로 놓는다(`SpawnBossReturnPointIfCleared`). 전투 잠금을 끈 던전에서는 동작하지 않는다. |
| 공격 패턴 선택 | M2-4 알려진 제한(공격 GA가 여럿이면 `Ability.EnemyAttack`이 모두 나감) 해결: `UEnemyAttackBTT`가 같은 태그 어빌리티 중 활성화 가능하고 목표 거리가 `PatternMinRange`~`PatternMaxRange` 안인 것 하나를 `PatternWeight` 비중으로 골라 `TryActivateAbility`. 일반 적(공격 하나)은 기본값이라 예전과 같다. 보스 BT는 `BT_Enemy_Chase` 재사용(사거리 = 가장 먼 패턴). |
| 체력 절반 이하 소환 (2026-12-02 사용자 요청) | `UEnemySummonGA`: 준비 → 주인 둘레 `SummonRadius` 원 위(주인 → 그 점 선 검사로 폰을 막는 벽·문에 걸리면 `WallPullback`만큼 앞에, 그다음 내비 투영 — 벽 너머 칸에 나오던 문제 수정)에 `SummonEntries`(적 클래스·비중)에서 `SummonCount`마리 → 회복. 이 GA가 부른 적이 `MaxAliveSummons` 이상 살아 있으면 쓸 수 없다. 소환된 적은 `AEnemyChar::SetDropsEnabled(false)`(부산물 파밍 방지, `bSummonsDropLoot`), `bSummonsDieWithOwner`면 주인 `AddLinkedMinion` → 주인이 죽을 때 `DieWithOwner`(체력 0, 처치 훅·드롭 없음)로 함께 죽고(2026-12-02 사용자 결정), 스스로 칸 적 무리에 등록되어 전투 잠금은 소환된 적까지 죽어야 풀린다. 체력 조건은 기반 `UEnemyAttackGA::PatternMaxHealthRatio`(주인 체력 비율이 이 값 이하일 때만 활성화, 기본 1)로 건다. 거대 거미: 0.5 이하, 광산 거미 2 : 거미줄 거미 1, 2마리씩, 동시 3, 쿨 12초, 비중 4. 보스 체력은 600 → 450으로 너프(같은 요청). |
| 보스 공격 수치 | EnemyData 행에는 공격 수치가 한 벌뿐이라 보스 GA는 `bApplyEnemyDataAttack` = false, 수치는 GA BP 기본값(T035). 능력치·AI 거리·피격 반응은 EnemyData `GiantSpider` 행. |
| 거미집 | `UEnemyHazardGA`(준비 → 목표 자리에 `AEnemyHazardAct` 장판 n개 → 회복, 경로 표시 = 정사각형, 동시 개수 제한) + `AEnemyHazardAct`(주기마다 겹친 적 진영 대상에 `TargetEffects`를 주인 ASC로 건다, 주인이 죽으면 효과를 멈추고 수명으로 사라진다). 조준을 고정하는 순간(`GetTelegraphShape`) 사거리로 자른 목표 거리를 `LockedCastDistance`에 저장해 경로 표시 중심과 첫 장판 자리를 같게 한다(T033, 사용자 승인 예외 수정으로 헤더에 private 멤버 추가 — 2026-12-02 Claude 검토 완료). 감속은 `GE_Enemy_WebSpider_Slow` 재사용(`SetByCaller.Duration` 0.75 > 주기 0.5). 회랑 향로 망령 장판(추가 목표)도 같은 클래스. |
| 개발 명령 | `RA.GoFloor <층>`(Shipping 제외, `DungeonSubsys.cpp`): 던전에서 그 층으로 바로 옮긴다. 전투 잠금 중에는 거절. 보스 확인용. |
| 보스 표시 | `AEnemyChar::bIsBoss`·`DisplayName`. `UEnemyEncounterSubsys::OnBossChanged`(등록·사망·제거) → `UBossHealthBarWdgt`(화면 위 체력 바, 사용자 결정). |
| 보상 | 창 제작서(일반) = 의뢰 `RewardItems`(아이템 `DA_Item_RecipeBook_Spear_Common`, 창고에 들어오며 `DA_Recipe_Spear_Common` 해금). 희귀 제작서 4종 = 보스 드롭 `DT_Enemy_GiantSpider_Drop`(2026-12-02 사용자 결정). 통합 때 `DA_Shop_Town`의 임시 진열 4줄을 지우고 `BuyPrice` 0. |
| 판금 전설 보호막 | `Plate.BossShieldRatio`(보스전 시작 보호막)는 연결하지 않는다: 전설 등급은 MVP 밖(README 4.1 "추가 목표")이라 얻을 수 없다. 연결할 때는 `OnBossChanged(true)`에서 플레이어에게 보호막 GE를 거는 방식으로 한다. |

### 타격 피드백·조작 안내·연출 (2026-12-02, M3-2, 사용자 결정, 구조 #50, 본문 T036·T037·수치 T038, 통합 `feat-m3-2-integrate`)

| 항목 | 결정 |
| :--- | :--- |
| 피드백 묶음 | `FImpactFeedback`(셰이크 클래스·세기·최대 거리, 나이아가라·오프셋·배율, 사운드·볼륨·피치) 하나를 `UFeedbackSubsys::Play`로 재생한다. 칸: 무기 타 `ImpactFeedback`(휘두름당 한 번, 히트 스톱·줌과 같은 조건)·`HitFeedback`(대상마다), `UHitReactComp::ReactFeedback`, `ARuneEffectAct::StartFeedback`·`ApplyFeedback`, `UEnemyAttackGA::AttackFeedback`(EndWindup)·`HitFeedback`, `AEnemyChar::DeathFeedback`, `UDodgeGA::DodgeFeedback`, `ACrackedWallAct::BreakFeedback`. 비운 칸은 아무 일도 없다. 기존 BP 이벤트(`OnHitReacted`·`OnRuneEffectApplied` 등)는 그대로 둔다. 히트 스톱·줌은 기존 칸. |
| 셰이크 (사용자 결정) | 강한 순간에만(무기 3타·플레이어 피격·보스 패턴·충격파·폭발). 에셋 = `CS_` BP(`UDefaultCameraShakeBase` 자식, EngineCameras 플러그인), C++ 셰이크 클래스는 만들지 않는다. 옵션에서 끌 수 있다. |
| 옵션 | `UGameOptionSubsys`(게임 인스턴스, `config=GameUserSettings`): `bCameraShakeEnabled`·`CameraShakeScale`. 게임 저장(`URASG`)과 따로 `Saved/Config/<플랫폼>/GameUserSettings.ini`에 남는다. 항목은 Config 프로퍼티 + 게터/세터로 더한다. |
| 이펙트·소리 에셋 (사용자 결정) | 연결 구조 + 엔진·Starter 기본 에셋 임시. 사람이 교체할 자리 목록은 통합 때 정리한다. |
| 조작 안내 (사용자 결정) | 상시 HUD 패널 대신: 새 게임이면 **거점 안 훈련장**에서 단계 과제형 튜토리얼(건너뛰기 가능, 끝내면 `FTownState::bTutorialCompleted` 저장), 이후에는 Esc 시스템 메뉴 옆 조작 안내. |
| 훈련장 | `ATrainingZoneVol`(거점 레벨 볼륨, 구역 판정은 `ZoneBox` 박스 컴포넌트 — 에디터 MCP로 스폰한 볼륨은 브러시 모양이 없어 통합 때 더했다): 안에 있는 동안 `ARAPC::SetCombatInputEnabled`·`SetMapInputEnabled`(나가면 되돌림). 새 게임이면 BeginPlay 뒤 폰을 `TutorialStartPoint`로 옮기고 `UTutorialSubsys::StartTutorial(TutorialDefinition)`. 허수아비 등 연습 대상은 레벨 배치. |
| 거점 지도 (2026-12-02 사용자 요청) | 거점에서도 Tab이 열린다(`PC_Player_Town.bMapInputEnabled` = true, `MapWidgetClass` = `WBP_Town_Map`). 왼쪽 간이 지도 `UTownMapGridWdgt`(`WBP_Town_MapGrid`, NativePaint: 월드의 `ATownFacilityAct` 사각형·이름, `ATrainingZoneVol` 구역, 플레이어 점·방향. 범위는 이 액터들을 감싼 상자 + `WorldMargin`, 레벨 좌표를 코드에 두지 않는다) + 오른쪽 탐사 배낭(`WBP_Backpack`, 튜토리얼 퀵슬롯 단계용). 처음에는 훈련장 안에서만 Tab이 켜져, 시설로 가는 조사 단계 다음의 Tab 단계가 넘어가지 않았다. |
| 허수아비 회복 (2026-12-02 사용자 요청) | `ATrainingDummyChar`(`ACombatChar` 자식, `BP_Town_TrainingDummy`의 부모): `Event.Stat.Damaged`마다 회복 타이머를 `RegenDelay`(0.5초)로 다시 걸고, 끝나면 체력 += 최대 체력 × `RegenRatio`(1). 연타 중에는 기다렸다가 마지막 타격 0.5초 뒤 회복. |
| 튜토리얼 | `UTutorialDefinitionDA`(단계 = 제목·설명·완료 이벤트 태그·횟수·지급 아이템) + `UTutorialSubsys`(월드). 완료 이벤트는 `Tutorial.*`(ARAPC 입력 알림) 또는 플레이어 ASC GameplayEvent(`Event.Rune.BasicHit`·`ComboFinisherHit`). 표시 = `UTutorialWdgt`(거점 PC `HUDWidgetClasses`, 진행 중일 때만 보임, 건너뛰기 버튼). 코드에 단계·문구가 없다. |
| 시스템 메뉴 (사용자 결정) | 다른 창이 없을 때 Esc → `USystemMenuWdgt`(계속·조작 안내·설정(셰이크)·게임 종료(확인), 튜토리얼 중이면 건너뛰기). 떠 있는 동안 게임을 멈춘다(`bPauseWhileSystemMenu`). 던전에서 종료하면 출발 직전 상태로 돌아간다는 경고(저장 규칙, M2-6). |
| 체력 연출 (사용자 요청·결정) | `AEnemyChar::HealthCinematics`(`FEnemyHealthCinematic`: 체력 비율, `LS_` 시퀀스, 바인딩 태그, 도약 시간·높이, 착지·포효 피드백, 포효 애니메이션). 체력이 비율 이하로 처음 내려가면 `UCinematicSubsys::PlayEnemyCinematic`: 모든 `ACombatChar`에 `State.Cinematic`·`State.Invincible`(적 행동 정지·피해 0, 플레이어 콤보·회피 취소) → ARAPC가 HUD를 숨기고 입력 무시 → 적이 지금 칸 가운데로 포물선 도약(플레이어가 겹치면 밀어냄) → 포효 애니메이션·피드백 + 시퀀스(원점 = 칸 가운데·적 방향, `Boss`·`Player` 바인딩 태그를 런타임에 묶음, 끝나면 상태 복원) → 풀림. 시퀀스가 없으면 `HoldDuration` 정지. 거대 거미 = 0.5(소환 패턴과 같은 비율 — 연출이 끝난 뒤 소환이 나간다). 코드에 보스 이름이 없다. |

### 확장성 테스트와 패키징 (2026-12-03, M3-3, 사용자 결정)

| 항목 | 결정 |
| :--- | :--- |
| 더미 던전 | 코드 수정 없이 데이터만으로 붙었다(테스트 020): `DA_Dungeon_Dummy`(`DA_Dungeon_OldMine` 복제 → 층 2개 = 5×3 격자층 + 보스층, 보스 = 광석 딱정벌레, 판매가 칸 9·표식 40, 리롤 4) + 격자 프리셋 `DT_Dungeon_Dummy_GridPreset`(← `Data/Test/DummyGridPreset.csv`, 5×3·입구 (0,1)) + 적 표 `DT_Dungeon_Dummy_Enemy`(← `Data/Test/DummyEnemy.csv`, 벌레·거미줄 거미) + 던전 레벨(`DungeonLevel`). 표식·발견물·3지선다 풀은 옛 광산 것을 그대로 썼다. 출정 게시판에 올리려면 `UExpeditionDS::ExpeditionDungeons`에 한 줄(설정)만 더한다 — 이번에는 테스트 레벨에서만 확인한다(사용자 결정). |
| 더미 무기 | `DA_Weapon_Dummy`(`DA_Weapon_Hammer` 복제 → "더미 대검", 타별 피해 0.7/0.7/2.2·판정 길이·반지름·2타 대시 200·3타 밀림 3) 하나로 붙었다. 타 수는 `Steps` 길이이고 몽타주 섹션과 맞으면 된다. 거점에서 얻게 하려면 제작식 DA(+ 필요하면 제작서 아이템 DA)만 더한다. |
| 데이터만으로 안 되는 곳 | 무기 메시는 데이터(`Mesh`·`SkeletalMesh`)만 넣으면 붙는다(2026-12-11). 적 수치는 적 BP의 `EnemyData` 행 핸들에 묶여 있어 같은 적을 던전마다 다른 수치로 쓰려면 적 BP 자식을 하나 더 만든다(데이터 작업, 코드 수정 아님). 보스 체력 바는 적 BP의 `bIsBoss`일 때만 뜬다. |
| 패키지 | Shipping으로 확인한다(사용자 결정). `Content/RA/Test/`는 `DirectoriesToNeverCook`으로 패키지에서 뺀다(사용자 결정 — AssetManager가 `/Game/RA` 전체를 AlwaysCook으로 스캔해 테스트 데이터 에셋까지 들어가던 문제). 본편 에셋은 테스트 폴더를 참조하지 않는다(통합 때 확인). 개발용 명령(`RA.GoFloor`·`RA.GiveTownItem`·`RA.GiveGold`·`RA.SaveDelete`·`RA.SaveNow`·`RuneSet` 등)과 시험 지급(`bGrantTestEquipment`·`bGrantTestItems`)은 `!UE_BUILD_SHIPPING`으로 빠지고, 설정 값도 false다. `BP_PlayerChar`의 `bApplyTestLoadout` = false·`TestStartingItems` 비움. |

### 플레이 테스트 피드백 반영 (2026-12-03, M3-3, 사용자 요청·결정, 테스트 021, 7건)

| 항목 | 결정 |
| :--- | :--- |
| 거점 퀵슬롯 | `PC_Player_Town.QuickSlotBarClass` = `WBP_HUD_QuickSlotBar`, `ARAPC::bQuickSlotAlwaysEnabled` = true(전투 입력이 꺼진 거점에서도 1·2·3). 쓸 수 없는 아이템(귀환 부적·조명탄)은 어빌리티가 거절한다. |
| 튜토리얼 퀵슬롯 단계 | 지급 아이템을 `UInventoryComp::AddItemToQuickSlot`(소모품이면 빈 퀵슬롯부터)으로 넣는다. 전에는 배낭에 들어가 1을 눌러도 쓸 것이 없었고, 거점 전투 입력이 훈련장 밖에서 꺼져 단계가 끝나지 않았다. |
| 금 간 벽 이펙트 | 무기 타 `HitFeedback`은 진영이 있는 대상에만 나온다(벽 제외). 벽은 상시 이펙트 `ACrackedWallAct::AmbientEffect`(나이아가라 컴포넌트, `BP_CrackedWallAct` = `NS_CrackedWall_Dust`, `FountainLightweight` 템플릿 임시)로 부술 수 있음을 보인다. |
| 체력 표시 | `UCombatHealthBarWdgt` 하나: 능력치 초기화(`InitStats`)는 변경 델리게이트를 부르지 않으므로 묶인 대상의 최대 체력이 0으로 보이는 동안 매 틱 다시 읽는다(12-03, 처음에 "0/0"으로 보이던 문제). 플레이어 HUD `WBP_HUD_PlayerHealth`(`bFollowOwningPawn`, 왼쪽 아래, 체력 바 + 방어막 바 + 수치, `PC_Player`·`PC_Player_Town`의 `HUDWidgetClasses`), 적 머리 위 `WBP_Enemy_HealthBar`(`bHideWhenDead`, `AEnemyChar::HealthBarWidget` 화면 공간 위젯 컴포넌트 + `HealthBarWidgetClass`·`HealthBarHeight`, 보스는 화면 위 바만). 광산 적 5종 BP에 지정. |
| 피해 숫자 | `ACombatChar::bShowDamageNumbers`(플레이어 false)면 메타 속성 `Damage` > 0일 때 `ARAPC::ShowDamageNumber` → `UDamageNumberWdgt`(`WBP_HUD_DamageNumber`, 떠오르며 사라짐: `Lifetime`·`RiseSpeed`·`RandomOffsetX`·`FadeRatio`). 방어막이 흡수한 피해도 포함한 들어온 피해량이다. 거의 동시에 같은 자리(`DamageNumberStackRadius` 150cm, `DamageNumberStackWindow` 0.5초)에 뜬 숫자는 `ARAPC`가 서로 다른 줄(`StackIndex`)을 주고 위젯이 `StackSpacing`(26px)씩 위에서 시작해 겹치지 않는다. 허수아비에도 뜬다. |
| 새 지도 가격 (사용자 결정) | `UDungeonDefinitionDA::NewMapPrice`(기본 50G)·`NewMapFreeRule`. 옛 광산 = `WhenNoMaps`: 보관함·정산 대기에 **어느 던전 지도도** 없으면 무료. 이후 지역 = `GrantOnUnlock`(기본값): 출정 목록(`UExpeditionDS::ExpeditionDungeons`)에 처음 들어 있을 때 빈 지도(새 MapSeed) 1장을 보관함에 한 번 넣고 `FTownState::FreeMapGrantedDungeons`(저장)에 적는다 — 지역 해금 시스템이 생기면 출정 목록을 해금으로 거르는 곳에서 같은 함수(`GrantUnlockFreeMaps`)가 쓰인다. 보관함이 가득 차면 지도 판매 때 다시 시도한다. `StartNewExpedition`이 골드를 빼고 모자라면 거절, 출정 항목 문구 "{Dungeon} 새 지도로 출정 (50G)/(무료)". |
| 회피 중 적 통과 (사용자 요청) | `UDodgeGA`가 진행 중 캡슐의 `IgnoredChannelsWhileDodging`(기본 Pawn) 응답을 Ignore로 바꿔 적 사이를 빠져나간다(벽·바닥은 그대로 막힘). 끝날 때 아직 적과 겹쳐 있으면 겹침이 풀릴 때까지 최대 `MaxExtraIgnoreTime`(0.5초, `OverlapCheckInterval` 0.05초마다 확인) 더 유지한 뒤 원래 응답으로 되돌리고, 그래도 겹치면 이동 컴포넌트의 밀어내기에 맡긴다. 값은 `GA_Player_Dodge` 기본값. |

### 3인칭 전환과 레이더 (2026-12-03, M3-3, 사용자 결정, 테스트 022)

쿼터뷰(고정 카메라 + 커서 조준)를 **마우스로 카메라를 돌리는 3인칭**으로 바꿨다. 락온은 없다.

| 항목 | 결정 |
| :--- | :--- |
| 카메라 | `APlayerChar::CameraBoom`이 컨트롤러 회전을 따른다(`bUsePawnControlRotation`). 기본 길이 450·`TargetOffset` Z 90·지연 14, **벽에 닿으면 스프링 암 충돌 검사로 카메라를 당긴다**(`bDoCollisionTest`, `ProbeSize` 12, `ECC_Camera`, 12-03 사용자 요청으로 다시 켬. 처음 결정은 "벽을 통과해 보임", 이어서 벽 숨기기를 시험했다). 적(`AEnemyChar`)의 캡슐·메시는 BeginPlay에서 `ECC_Camera`를 무시한다 — 보스가 가까이서 돌진해 카메라와 플레이어 사이로 들어오면 카메라가 보스 몸 안까지 순간 당겨지던 문제(2026-12-12). 벽 숨기기는 코드만 남기고 기본 꺼짐(`bHideCameraOccluders` = false. `APlayerChar::UpdateCameraOccluders`: 매 틱 카메라 → 캐릭터 `ECC_Camera` 구 스윕을 이어 하며 폰이 아니고 수직 면(|법선 Z| ≤ `OccluderMaxNormalZ`)인 컴포넌트를 `SetHiddenInGame`, 더 이상 가리지 않으면 되돌림. 충돌은 그대로. `bHideCameraOccluders`·`OccluderTraceRadius`·`MaxOccluders`는 `BP_PlayerChar` 기본값). 길이·높이·어깨 오프셋(`SocketOffset`)·지연은 `BP_PlayerChar`의 CameraBoom 기본값. 타격 줌(`PlayImpactZoom`)은 그대로 붐 길이를 당긴다. |
| 마우스 회전 | `ARAPC::LookAction`(`IA_Look`, Axis2D, `IMC_Player`의 Mouse XY) → `OnLook`이 컨트롤러 Yaw·Pitch를 직접 돌린다. 감도 = `LookSensitivity`(PC BP 기본값 0.4) × 옵션 `UGameOptionSubsys::MouseSensitivityScale`(0.2~3, Esc 메뉴 설정 슬라이더, 사용자 결정), Pitch는 `CameraPitchMin`~`CameraPitchMax`(−60~5, 12-03 상한을 25에서 낮춤: 올려다보면 카메라가 바닥 밑으로 내려가 바닥이 뚫려 보였다), `bInvertLookY`. 폰을 잡을 때 Yaw = 폰 정면, Pitch = `InitialCameraPitch`(−20). |
| 캐릭터 방향 | 이동 방향을 본다(`bOrientRotationToMovement`, 사용자 결정). `State.AimLocked`(공격 중 방향 고정)이 붙어 있는 동안은 이동 입력으로 돌지 않는다(`APlayerChar::HandleAimLockedChanged`). 커서를 바라보던 `bFaceCursor`·`FaceCursorRotationRate`는 지웠다. |
| 공격 방향 | 클릭한 순간의 **카메라 Yaw**(`ARAPC::GetAimYaw`). 콤보 시작 때 폰을 그 방향으로 돌리고, 다음 타 예약은 `Event.Input.Attack`의 `EventMagnitude`에 같은 Yaw를 담는다(`UComboAttackGA`는 바꾸지 않았다). 돌리지 않는 조건 = `AimTurnBlockedTags`(이전 `FaceCursorBlockedTags`, 기본 `State.AimLocked`) 또는 회피 중. |
| 커서·입력 모드 | 평소 `FInputModeGameOnly` + 커서 숨김. 커서 화면(`IsCursorScreenOpen`: 지도·시설·결과창·완료 화면·3지선다·교체 팝업·시스템 메뉴)을 열면 `ApplyUIInputMode`(커서 보임·화면 가운데, `FInputModeGameAndUI`), 닫으면 `ApplyGameInputMode`(다른 커서 화면이 남아 있으면 커서 유지). 커서 화면이 떠 있거나 연출·사망 중이면 카메라가 돌지 않는다. |
| 레이더 | `URadarWdgt`(`WBP_HUD_RadarView`)를 `WBP_HUD_Radar`(왼쪽 위 24px, 180×180)에 넣어 `PC_Player`·`PC_Player_Town`의 `HUDWidgetClasses`에 더했다. **카메라 정면이 위**(사용자 결정), 가운데 화살표 = 캐릭터가 향한 방향, 시야 선(`ViewConeHalfAngle`), 점 = `TrackedTags`(기본 `Team.Enemy`) 중 `IgnoredTags`(`State.Dead`) 없는 `ACombatChar`, 보스(`AEnemyChar::IsBoss`)는 큰 주황 점, 범위(`RadarRange` 2500cm) 밖은 가장자리에 흐리게. 수치·색은 `WBP_HUD_RadarView` 기본값. 거점 HUD 골드 패널은 레이더 오른쪽(왼쪽 여백 220)으로 옮겼다. |
| 문구 | 시스템 메뉴 조작 안내 "마우스 이동 — 카메라 회전 (공격은 카메라가 보는 방향)", 튜토리얼 1·2·7단계 문구를 3인칭·퀵슬롯 지급에 맞췄다. |

### 탐지 반경·물약 등급·조명탄 빛 (2026-12-03, M3-3, 사용자 결정, 테스트 023)

README에 있으나 구현하지 않았던 세 가지(T040)를 채웠다.

| 항목 | 결정 |
| :--- | :--- |
| 탐지 반경 | `UStatAttrSet::MarkDetectRadius`(cm, `DT_Player_InitStats` 800). `UDungeonSubsys::UpdateMarkDetection`이 0.25초마다 플레이어 ASC의 반경 안에 칸 중심이 들어온 미조사·미방문·미공개 표식 칸을 `RevealCells`(조명탄과 같은 경로 — 지도에 흐리게, 판매가 제외). 레이더(`URadarWdgt::bShowMarks`)는 반경 안의 조사하지 않은 `ADungeonMarkAct`를 하늘색 마름모로 그린다. 함정은 없어 표식만. |
| 가죽 방어구 | `GE_Armor_Leather_Stat`에 `DodgeCooldownRate` MultiplyCompound = CT `Leather.DodgeCooldownRatio`(0.9~0.7), `MarkDetectRadius` MultiplyCompound = CT `Leather.DetectRadiusRatio`(1.25/1.3/1.35/1.4/1.5, `Data/Armor/Stat.csv`). `UDodgeGA::ApplyCooldown`이 쿨다운 시간에 `DodgeCooldownRate`(최소 0.05)를 곱한다. |
| 회복 물약 등급 | 등급 = 아이템 DA 셋(`DA_Item_HealPotion` 하급·`_Mid` 중급·`_High` 상급), 같은 `GA_Item_HealPotion`·`GE_Item_HealPotion`. `UItemDefinitionDA::UseAbilityLevel`(1/2/3)을 `UInventoryComp`가 어빌리티 레벨로 주고 `UItemEffectGA`가 GE 레벨로 넘겨, 계수 CT `HealPotion.HealRatio` 열 1/2/3(0.4/0.6/0.85, `Data/Item/Stat.csv`)을 고른다. 칸당 3/2/1개, 구매 30/60/110G·판매 12/25/45G. `DA_Shop_Town` 진열 = 중급 누적 200G·상급 450G. |
| 조명탄 빛 | `UItemFlareGA`: `LightClass`가 비면 폰에 `UPointLightComponent`(`LightIntensity` 8000·`LightRadius` 2000·`LightColor`·`LightOffset` Z 250, 그림자 없음)를 붙여 `LightDuration`(20초) 뒤 지운다. 지도 공개(`RevealRadius` 1칸)는 그대로. |

### 미개방 칸 봉쇄·벽 높이·정산 커서 (2026-12-03, M3-3, 사용자 결정, 테스트 024)

3인칭이 되며 통로·낮은 벽 너머가 다 보여서, 통로를 처음부터 막아 두고 칸을 열 때 연다.

| 항목 | 결정 |
| :--- | :--- |
| 봉쇄 | `UDungeonDefinitionDA::bSealUnopenedCells`(기본 true). `UDungeonSubsys::RefreshSealDoors`가 현재 층의 통로 경계마다 양쪽 칸이 모두 열리지 않았으면 봉쇄 문(`SpawnEdgeDoor`, 전투 잠금 문과 같은 `DoorClass`)을 두고, 하나라도 열렸으면 `OpenDoor`. 경계 키 `MakeEdgeKey`(남·서 변 → 이웃의 북·동). 층을 지을 때(`BuildFloor` 끝)·칸이 열릴 때·`SetEdge`(금 간 벽 파괴) 때 다시 맞춘다. |
| 칸이 열리는 때 | 적이 없는 칸은 플레이어가 들어간 순간(`Tick` → `OpenCell`), 적이 있는 칸은 전투 잠금이 풀린 순간(`UnlockCombatCell` → `OpenCell`). 입구는 시작하자마자 열린다. 열린 칸은 이번 출정·층별로 `RunFloorStates.OpenedCells`에 남아 층을 다시 지어도 열린 채다. 그래서 늘 지금 열린 칸과 그 바로 옆 칸만 보인다. |
| 전투 잠금과의 관계 | 잠글 때 봉쇄 문이 이미 있는 변에는 잠금 문을 놓지 않는다(들어온 변만 잠금 문). 풀리면 잠금 문은 열리고 나머지 변은 `OpenCell`이 연다. |
| 벽 높이 | `ADungeonModuleAct::WallHeight` 600(이전 250), 문 `ADungeonDoorAct::DoorSize` Z 610, 금 간 벽 `ACrackedWallAct::WallSize` Z 600. |
| 정산 커서 | 3인칭 이후 거점 HUD의 정산 대기 지도(판매·보관) 버튼을 누를 수 없었다. `ARAPC::bCursorWhilePendingMap`(`PC_Player_Town` = true)이면 `UExpeditionSubsys::HasPendingResult`인 동안 커서 화면으로 친다(`IsCursorScreenOpen`) — 커서가 보이고 카메라는 돌지 않으며 이동은 된다. `OnTownStateChanged`에서 정산이 끝나면 게임 입력으로 돌아간다. |
| 엔트리 구분선 | 거점 엔트리 WBP 8종의 `Divider` 높이 1 → 2px(스크롤·DPI 배율에서 1px 줄이 반올림으로 사라졌다). |

### 칸 모듈 필요할 때 짓기 (2026-12-07, M3-4, 사용자 결정)

폴리싱으로 모듈이 무거워지면 한 층 16칸을 모두 띄우는 비용이 커지므로, 층 데이터는 그대로 한 번에 만들고 **모듈 액터를 스폰하는 시점만** 늦춘다. 방 단위 레벨 전환은 검토 후 하지 않기로 했다.

| 항목 | 결정 |
| :--- | :--- |
| 스위치 | `UDungeonDefinitionDA::bSpawnModulesOnDemand`(기본 true). `bSealUnopenedCells`가 꺼져 있으면(통로 너머가 다 보이면) 무시하고 예전처럼 모두 짓는다. 층마다 `BuildFloor`가 `bOnDemandModules`로 정한다. 에디터 미리보기(`ADungeonGridAct`)는 그대로 전체를 그린다(`SpawnLayoutModules`). |
| 그대로인 것 | `GenerateLayout`·`GeneratePlacements`·시드·지도 기록·층 지형 사본·전투 잠금 대기 적(`PendingEnemies`)·전투 후 보상(`PendingRewards`)은 바뀌지 않는다. 지도 화면·표식 탐지·조명탄 공개는 데이터 기반이라 영향이 없다. |
| 보일 칸 | 기준 칸 = 열린 칸(`RunFloorStates.OpenedCells`) + 도착 칸(입구, 올라온 경우 아래층 계단 칸 — `BuildFloor(층, bArriveAtExit)`). 보일 칸 = 기준 칸 + 통로·금 간 벽으로 이어진 이웃(`GetConnectedNeighbors`) + 플레이어가 선 칸. 두 칸이 모두 안 열린 통로는 봉쇄 문이 닫혀 있어 그 너머는 보이지 않는다. |
| 짓는 시점 | `UpdateModuleStreaming`: `BuildFloor`(배치 뒤)·`OpenCell`(봉쇄 문을 열기 **전에**, 같은 틱)·`SetEdge`·칸 진입(안전장치). 보일 칸은 바로 `BuildCell(칸, true)`(이미 숨긴 채 지었으면 `SetCellVisible`로 숨김만 푼다). 짓은 칸은 층을 다시 지을 때까지 지우지 않는다. |
| 미리 짓기 | 보일 칸 바깥 `ModulePrebuildDepth`(기본 1) 연결 단계는 `HiddenBuildQueue`에 넣고 Tick이 `HiddenModuleSpawnsPerTick`(기본 2)개씩 숨긴 채(`SetActorHiddenInGame`) 짓는다. 문이 열리는 순간에는 숨김만 풀어 스폰이 한 프레임에 몰리지 않는다. 숨긴 칸은 닫힌 봉쇄 문 뒤라 닿을 수 없다. 0이면 미리 짓지 않는다. |
| 칸에 딸린 액터 | `BuildCell`이 모듈(`SpawnCellModule`) → 계단·1층 귀환 지점(`SpawnCellFixtures`) → 금 간 벽(`SpawnCrackedWall`, 경계당 하나 `EdgeWalls`, 양쪽 칸 중 하나라도 보이면 보임) → 그 칸에 대기 중인 적 없는 칸의 발견물·표식(`DeferredPlacements`) 순서로 놓는다. 적은 그대로 전투 잠금 때, 전투 칸의 발견물·표식은 잠금이 풀릴 때 스폰한다. 보스방 귀환 지점은 끝낸 보스 칸이 열린 칸이라 이미 지어져 있다. |
| 봉쇄 문 | `RefreshSealDoors`는 양쪽 다 보이지 않는 경계에는 문을 두지 않는다. 칸이 보이게 되면 같은 호출에서 그 경계 문이 생긴다. |
| 내비게이션 | 동적 내비메시(`RuntimeGeneration=Dynamic`)가 런타임에 스폰한 모듈을 반영하는 방식은 예전(층을 지을 때 전부 런타임 스폰)과 같다. 칸은 그 이웃이 열릴 때 지어지므로 플레이어가 들어가 적이 스폰될 때까지 내비 재생성 시간이 있다. |

### 플레이 테스트 피드백 반영 2 (2026-12-07, M3-4, 사용자 요청·결정, 테스트 026, 7건)

| 항목 | 결정 |
| :--- | :--- |
| 돌진 거리 | 뒷걸음 뒤 돌진하는 적이 표시 길이의 절반도 못 가던 원인: 공격 몽타주의 애니메이션 루트 모션이 켜져 있으면 캐릭터 이동 컴포넌트가 루트 모션 소스(`MoveToForce` 돌진·뒷걸음)를 무시하고 애니메이션 속도로만 움직인다. `UEnemyAttackGA::bIgnoreAnimRootMotion`(기본 true)이면 공격 모션을 틀기 전에 AnimInstance 루트 모션 모드를 `IgnoreRootMotion`으로 두고 어빌리티가 끝날 때 되돌린다. |
| 전투 중 상호작용 | `ARAPC::bBlockInteractDuringCombat`(기본 true): `UDungeonSubsys::IsCombatLocked`인 동안 상호작용 후보가 없다(계단·성소 안내도 뜨지 않음). |
| 상호작용 대상 바꾸기 | 후보 = 겹친 `IInteractIntf` 중 `CanInteract`, 가까운 순(`GatherInteractables`). 지도가 닫혀 있고 커서 화면이 없을 때 `MapFloorAction`(마우스 휠·↑↓)으로 고른 대상(`SelectedInteractable`)을 앞뒤로 돌린다(`CycleInteractable`). 고른 대상이 후보에서 빠지면 가장 가까운 것. 후보가 둘 이상이면 안내 문구 = `UInteractPromptWdgt::CycleFormat`("{Label}   ({Index}/{Count} · 휠)"). |
| 튜토리얼 건너뛰기 | 3인칭 전환 뒤 커서가 숨어 HUD의 건너뛰기 버튼을 누를 수 없었다. 시스템 메뉴(Esc → [훈련 건너뛰기])로 건너뛰고, `WBP_HUD_Tutorial` 버튼 문구를 그 안내로 바꿨다. |
| 인벤토리(준비 칸) | **2026-12-07 아래 "거점 인벤토리 = 탐사 배낭"으로 대체.** `FTownState::PreparedLoadout`를 "인벤토리"(출정 때 들고 가는 소모품)로 쓴다. 창고 [아이템] 탭(`WBP_Town_Storage`)에서 소모품을 [인벤토리로], 오른쪽 인벤토리 목록에서 [창고로] 옮긴다. 출정 화면은 들고 갈 인벤토리를 보기만 한다(옮기기 제거). 귀환·구출 정산은 창고에 넣기 전에 `UTownSubsys::KeepUsableItemsInLoadout`으로 쓸 수 있는 소모품을 인벤토리에 넣고(칸·MaxStack·MaxPerExpedition 규칙, 넘친 것만 창고), 결과창 `KeptSection`에 보인다(`FExpeditionReport::KeptItems`). |
| 분류 탭·일괄 판매 | `UTownItemGridWdgt`(보관함 목록)에 분류 탭(`CategoryTabs`: 전체·소모품·재료·부산물·제작서, 판매 목록은 "전체" 없이 시작)과 상점 판매용 [부산물 모두 팔기 ({Gold}G)](`bShowSellAll`·`SellAllCategories` = 부산물). 탭은 `CategoryTabContainer`(WrapBox)에 런타임으로 만든다. |
| 무기 공격 범위·창 돌진 | `UComboAttackGA::AttackRangeClass`(`BP_Player_AttackRange`, 하늘색 반투명 `MI_Player_AttackRange`) — 각 타 시작 때 판정 띠(구 스윕 범위)를 발밑에 깔아 캐릭터에 붙이고, 판정 뒤 `AttackRangeLingerTime`(0.15초)에 지운다. 망치·창 공용(`GA_Player_HammerCombo`). 창 3타 `DashDistance` 300 → 150. |

### 거점 인벤토리 = 탐사 배낭 (2026-12-07, M3-4, 사용자 결정, 테스트 027)

플레이 테스트 피드백 3. 거점의 창고·인벤토리 UI를 탐사 배낭 UI와 통일하고, 인벤토리에 넣은 것이 곧바로 탐사 배낭에 들어오게 했다.

| 항목 | 결정 |
| :--- | :--- |
| 상태 | 거점 인벤토리 = `FTownState::CarriedInventory`(`FInventorySnapshot`: 배낭·안전 주머니·퀵슬롯, 저장됨). 칸 수 = 배낭 `UTownDS::LoadoutBaseSlots`(6) + 방어구 배낭 보너스, 안전 주머니 `CarriedSafePouchSlots`(1) + 방어구 보너스, 퀵슬롯 `CarriedQuickSlots`(3). `UTownSubsys::EnsureCarriedInventory`가 `OnTownStateChanged`마다 칸 수를 맞추고 넘친 칸은 창고로 되돌린다. 예전 저장의 `PreparedLoadout`는 배낭으로 옮긴다(`NormalizeCarriedInventory`). |
| 동기화 | 거점 PC `ARAPC::bSyncTownInventory`(`PC_Player_Town` = true)면 폰의 `UInventoryComp::BindTownInventory`: 시작할 때와 `OnTownStateChanged`마다 거점 인벤토리를 칸 그대로 받아 오고(`PullFromTown`), 폰 쪽에서 바뀌면(줍기·옮기기·퀵슬롯 사용·튜토리얼 지급) `SetCarriedInventory`로 돌려 보낸다. 거점에서 버리기는 파기 대신 창고로 돌려보낸다(`MoveCarriedToStorage`). 그래서 Tab 배낭·창고·출정 화면이 같은 인벤토리를 본다. |
| 출정 | `StartNewExpedition`·`StartExpeditionWithStoredMap`이 `CarriedInventory`를 `FExpeditionLaunch::Inventory`로 옮기고 비운다(출정 실패면 되돌림). 던전의 `UInventoryComp`가 칸 그대로 넣는다(`FExpeditionLaunch::Loadout` 대체). |
| 귀환·구출 | 무사 귀환: `KeepUsableItemsInCarried`가 쓸 수 있는 소모품을 같은 구역·칸 규칙으로 인벤토리에 남기고(칸·MaxStack·MaxPerExpedition) 나머지는 창고. 구출: 안전 주머니만 같은 함수로. 결과창 `KeptSection`(`FExpeditionReport::KeptItems`). |
| 창고 화면 | 창고 [아이템] 탭 = 왼쪽 `UTownStorageSlotsWdgt`(`WBP_Town_StorageSlots`: 분류 탭 + 배낭과 같은 칸 `WBP_Inventory_Slot` + 선택 정보 패널(이름·설명·보관 수·판매가, 소모품이면 [인벤토리로])) + 오른쪽 `WBP_Backpack`(폰 인벤토리 = 거점 인벤토리). 창고 칸 ↔ 배낭 칸은 끌어서 옮긴다(`UInventorySlotDDO::bFromStorage` → `MoveStorageToCarried`(소모품만, 그 칸 또는 자동) / `MoveCarriedToStorage`). 칸 클릭 = 선택 + 설명. 출정 화면의 인벤토리도 `WBP_Backpack`. |
| 분류 탭 크기 | 런타임 탭 버튼은 `UTownItemGridWdgt::AddTabButton`(글자 `CategoryTabFontSize` 12, 안쪽 `CategoryTabPadding` 8/1) 하나로 만든다(기본 글꼴 24가 너무 컸다, 상점 판매 목록 포함). |
| 튜토리얼 건너뛰기 | Esc는 시스템 메뉴라 따로 `T` 키(`IA_SkipTutorial`, `ARAPC::SkipTutorialAction`): 커서 화면이 없고 튜토리얼 중이면 `UTutorialSubsys::SkipTutorial`. 안내 `WBP_HUD_Tutorial` "T: 훈련 건너뛰기". |
| 휠 안내 | 상호작용 안내(`UInteractPromptWdgt`)에서 "(n/m · 휠)" 표시를 뺐다. 대상 바꾸기(휠·↑↓)는 그대로이고 안내는 튜토리얼 조사 단계 문구(`DA_Tutorial_Training`)에 있다. |
| 돌진 끝까지 | 애니메이션 루트 모션 무시는 적 데이터 열 `FEnemyDataRow::bIgnoreAnimRootMotion`(기본 true, `EnemyData.csv`)로도 바꾼다. 표시 끝을 지나가는 거리는 같은 행의 `ChargeOvershoot`. |

---

### 외부 에셋 적용: 적 메시·애니메이션과 무기 메시 (2026-12-11, 사용자 결정, 테스트 028)

Infinity Blade(전사·무기), Paragon Gruntling, Sketchfab 거미 에셋을 게임에 붙였다. 원본은 `Content/_ExternalAssets/{InfinityBlade,Enemy,Spider}`에 두고 **쓰는 것과 그 의존 에셋만 남겼다**(1024개 → 66개, 약 54MB, 일반 git). 코드에 에셋 이름이 없다.

| 항목 | 결정 |
| :--- | :--- |
| 적 애니메이션 | 적 메시마다 애님 블루프린트를 만들지 않고 네이티브 `UEnemyAnimInst`(`FAnimInstanceProxy` 직접 평가) 하나를 쓴다. 적 BP의 `AnimSet`(`FEnemyAnimSet`: 대기·이동·사망 시퀀스, 이동 기준 속도와 배속 범위, 블렌드 속도, 몽타주 슬롯)에 대기 애니메이션이 있으면 `AEnemyChar::BeginPlay`가 메시 애님 클래스를 `UEnemyAnimInst`로 바꾼다. 속도로 대기↔이동을 섞고, 죽으면 사망 시퀀스를 끝 프레임에서 멈추며, 공격 GA의 `Attack Animation`·피격 `HitMontage`는 슬롯(`MontageSlotName`)으로 위에 덮는다. 대기 애니메이션이 비면 예전처럼 BP의 애님 클래스(마네킹 `ABP_Unarmed`)를 쓴다. |
| 적 매핑 | 광산 벌레 = Gruntling Exodus ×0.85, 광석 딱정벌레 = Gruntling Guardian ×1.05, 광산 박쥐 = Gruntling Avalanche ×0.7(셋 다 오른손 `Weapon_H`에 곡괭이 `HeldMesh`, 공격 = 검 휘두르기), 광산 거미 = 거미 ×1.4 암녹색, 거미줄 거미 = 거미 ×1.2 흰색(공격 = 거미 Attack_1 / Attack_2), 거대 거미 = 거미 ×3.0 원래 색(근접·돌진 Attack_1, 거미집·소환 Attack_2). 색은 거미 머티리얼 인스턴스 `MI_Enemy_<적>_Body`(`DiffuseColor`·`DiffuseColorMapWeight`). 피격 = Gruntling `React_Heavy_Front2` / 거미 `Damage`(보스는 피격 모션 없음). |
| 손에 든 물건 | `AEnemyChar::HeldMesh`(스태틱 메시 컴포넌트, 충돌 없음) + `HeldMeshSocket`(비면 붙이지 않음). |
| 피격 모션 | `UHitReactComp::HitMontage`가 `UAnimSequenceBase`가 되어 시퀀스도 넣을 수 있다(`HitAnimSlot` 동적 몽타주). |
| 무기 메시 | `APlayerChar`가 스태틱·스켈레탈 무기 컴포넌트를 가지고, 장착 무기가 바뀔 때(`ACombatChar::OnEquippedWeaponChanged`)·BeginPlay에 `UWeaponDefinitionDA::SkeletalMesh`(없으면 `Mesh`)를 `AttachSocketName`(비면 `APlayerChar::DefaultWeaponSocket`) 소켓에 `AttachOffset`으로 붙인다. 소켓이 없으면 경고 로그 `[Weapon]`. 망치 = `SK_Forging_ForgeHammer01`, 창 = 지팡이 `SM_Stf_StaffofAncients`(창 메시가 없어 임시). |
| 플레이어 | 아래 "겉모습 메시와 적 뼈 고정"으로 대체(2026-12-12): 에셋 리타깃 없이 런타임에 `SK_CharM_Forge`가 마네킹 포즈를 따른다. |

### 외부 에셋 적용 2: Fab 에셋·던전 장식·아이콘 (2026-12-11, T042, 사용자 결정, 테스트 029)

사용자가 받아 둔 Fab 에셋을 붙이고, **쓰는 것과 그 의존 에셋만** `Content/_ExternalAssets/`에 남겼다(받은 에셋 약 5.7GB → 남긴 것 약 245MB, 일반 git). 쓰지 않는 원본은 저장소 밖 `C:\GeunSu\RA\_AssetBackup_2026-12-11\Content\`에 같은 상대 경로로 옮겨 두었다(되돌리려면 에디터를 닫고 그 폴더 내용을 `RA/Content/`에 그대로 복사). 위 "외부 에셋 적용"의 적 매핑 중 벌레·딱정벌레·박쥐를 이 결정이 대체한다.

| 항목 | 결정 |
| :--- | :--- |
| 적 매핑 (대체) | 광산 벌레 = `MonsterForSurvivalGame` Slime(PBR, ×0.9), 광석 딱정벌레 = `Low_poly_Ant` 개미(×0.8, 이동 기준 속도 180), 광산 박쥐 = Swarm08(PBR, ×1.0, 이동 기준 속도 360). 셋 다 메시 Yaw −90, 손에 든 곡괭이(`HeldMesh`) 없음, 대기·이동·사망·피격·공격을 각 팩의 시퀀스로(`AnimSet`·`HitReactComp.HitMontage`·공격 GA `AttackMontage`, 재생 속도 1). 거미 3종은 그대로. |
| 무기 | 창 = `FreeMeleeWeaps/SM_Spear`(지팡이 대체). 창 공격 모션은 아래 "창 공격 모션: 타별 애니메이션". 타격음은 넣지 않는다(2026-12-12 사용자 요청: `METALLIC` 큐가 4.6~5초 울리는 금속음이라 맞을 때마다 겹쳐 귀가 아팠다. 망치·창의 소리 칸을 비웠고 에셋은 `_ExternalAssets/METALLIC`에 남겨 두었다). |
| 이펙트 | 임시 `NS_Feedback_*` 자리를 `NiagaraExamples`로 바꿨다: 타격 = `NS_Impact_Metal`, 충격(충격파·방어막 폭발·적 사망) = `NS_Dirt_Explosion_Small`, 폭발(금 간 벽·보스 착지) = `NS_Dirt_Explosion_Medium`, 화염 폭발 = `NS_Explosion_Small`. 벼락 연쇄 대상마다 `GrimzaFX` `NS_Lightning_circle_01a`(`ApplyFeedback`). `DA_Weapon_Dummy`(테스트 020)는 예전 것 그대로. |
| 반복 이펙트 | 피드백 칸에 반복(루프) 나이아가라를 넣으면 끝나지 않으므로 `FImpactFeedback::LoopingEffectDuration`(기본 1초) 뒤 `UFeedbackSubsys`가 끈다(`Deactivate`, 남은 입자는 사라질 때까지 둔다). 한 번 터지는 이펙트에는 영향이 없다. |
| 아이콘 | 룬 6종·아이템(부산물 6·재료 2·조명탄·귀환 부적·제작서 5)의 `Icon` = `_ExternalAssets/Icons/{RuneIcons,BeastTrophies}`. 회복 물약 3종·강철 주괴는 외부 아이콘이 없어 직접 그린 `Content/RA/Item/Icon/T_Item_HealPotion`·`_Mid`·`_High`·`T_Item_SteelIngot`(256px, LODGroup UI·밉 없음, 2026-12-13). |
| 던전 바닥·벽 | `ADungeonModuleAct::FloorMaterial`·`WallMaterial`(지정하면 색 대신 그 머티리얼). `M_Dungeon_WorldTiled`(월드 좌표 타일: `Albedo`·`Normal` 텍스처, `TileSize`, `Tint`, `Roughness`) → `MI_Dungeon_Floor`(석탄 바닥, 300)·`MI_Dungeon_Wall`(광산 암벽, 400). 머티리얼을 넣으면 역할별 바닥 색 구분(입구 초록 등)은 보이지 않는다. |
| 던전 장식 | `ADungeonModuleAct::Props`(`FDungeonModuleProp`: 메시·나이아가라·점광원(그림자 없음), 놓는 곳 `EDungeonPropPlacement` WallSide(막힌 벽 앞, `WallPropSpread`)/Corner(구석, 가운데를 봄)/FloorEdge(막힌 벽에서 `PropEdgeInset` 안쪽)/Center(칸 가운데, 2026-12-13), 확률·개수·오프셋·회전·무작위 Yaw·배율 범위, 역할 제한). 난수는 칸 좌표 + `PropSeedSalt`라 같은 칸은 다시 지어도 같은 장식이고 지형·적 난수열과 무관하다. 장식은 충돌·내비 영향이 없다. `BP_DungeonModuleAct_OldMine`(`Content/RA/Dungeon/Module/`): 횃불(`TorchFire` 불 + 주황 빛, 벽 높이 280), 나무 기둥(`OldMine` 각목 세움), 구석 수정(`StylizedCrystal` + 푸른 빛), 바닥 가장자리 수정·곡괭이·돌. `DA_Dungeon_OldMine.Modules` 네 역할 모두 이 BP. |

### 창 공격 모션: 타별 애니메이션 (2026-12-12, 사용자 요청, 테스트 030)

창이 망치 몽타주(마네킹 맨손 주먹 `MM_Attack_01~03`)를 같이 써서 어색했다. Fab 무료 팩 Mega Spear Animation Pack(UE4 스켈레톤)에서 세 동작만 UE5 마네킹으로 리타깃해 쓴다.

| 항목 | 결정 |
| :--- | :--- |
| 재생 방식 | `UWeaponDefinitionDA::ComboMontage`가 비어 있고 모든 타에 `FWeaponComboStep::Animation`이 있으면(`UsesStepAnimations`) `UComboAttackGA`가 타마다 그 시퀀스를 `StepAnimSlot`(기본 `DefaultSlot`) 동적 몽타주로 재생한다. 애님 노티파이 대신 타의 `HitTime`(판정)·`NextTime`(다음 타로 넘어갈 수 있는 시각) 타이머를 쓰고, 둘 다 애니메이션 기준 초라 `AnimPlayRate`(피니시는 × `FinisherAttackSpeed`)로 나눠 건다. `NextTime` 전에 들어온 입력은 예약했다가 그 시각에, 뒤에 들어온 입력은 바로 다음 타로 잇는다. 다음 타로 바꿀 때는 이전 몽타주 태스크를 먼저 끝내 어빌리티가 끝나지 않게 한다. `AnimStartTime`·`AnimBlendInTime`·`AnimBlendOutTime`도 타별. 몽타주가 있는 무기(망치)는 예전과 같다. |
| 창 데이터 | `DA_Weapon_Spear`: `ComboMontage` 비움, 1타 `AS_Player_Spear_Jab_Mid`(0.67초, 속도 1.15, 판정 0.26·다음 0.36), 2타 `AS_Player_Spear_Swing_HorizontalMid`(0.67초, 1.1, 0.3·0.4), 3타 피니시 `AS_Player_Spear_Thrust_Mid`(0.83초, 1.0, 0.4). 시각은 눈대중 값이다. 애니메이션은 `Content/RA/Weapon/Spear/Animation/`(스켈레톤 `SK_Mannequin`, 팩 에셋을 참조하지 않는다). |
| 팩 원본 | 리타깃한 세 동작은 팩을 참조하지 않아 팩(`SpearAnimationsV2`, 401개)은 저장소에 두지 않고 `C:\GeunSu\RA\_AssetBackup_2026-12-11\Content\SpearAnimationsV2`로 옮겼다. 다른 동작이 필요하면 그 폴더를 `RA/Content/`에 되돌려 놓고 에디터의 Retarget Animations(원본 UE4 `SK_Mannequin` → `SKM_Manny_Simple`)로 다시 만든다. 팩의 창은 별도 스켈레탈 메시(`SK_Spear`)라 쓰지 않고, 무기 메시는 그대로 `SM_Spear`를 손 소켓에 붙인다. |

### 겉모습 메시와 적 뼈 고정 (2026-12-12, 사용자 요청, 테스트 032)

| 항목 | 결정 |
| :--- | :--- |
| 플레이어 겉모습 | 애니메이션·몽타주·애님 노티파이·피격·연출은 모두 그대로 마네킹(`GetMesh()`, `SKM_Manny_Simple` + `ABP_Unarmed`)이 돌리고, 마네킹은 화면에서만 숨긴다. 그 자식 `APlayerChar::RetargetMesh`(`URetargetMeshComp`)에 `SK_CharM_Forge`(UE4 스켈레톤)를 넣으면 `URetargetPoseAnimInst`가 매 프레임 마네킹 뼈 회전을 같은 이름 뼈에 옮긴다(애님 BP·IK 리타기터·애니메이션 복제 없음). 메시를 비우면 예전처럼 마네킹이 보인다. |
| 옮기는 방법 | 뼈 컴포넌트 공간 회전 = 리더 회전 × 리더 기준 자세⁻¹ × 겉모습 기준 자세. 짝은 같은 이름, `BoneMap`(겉모습 → 리더)으로 바꿀 수 있다: `BP_PlayerChar` = `spine_02 → spine_03`, `spine_03 → spine_05`(UE4 척추 3개 ↔ UE5 척추 5개). 위치는 `TranslatedBones`(pelvis)만 리더 이동 × 키 비율(`HeightReferenceBone` pelvis 높이 비). 짝이 없는 뼈는 기준 자세로 부모를 따른다. 리더는 보이지 않아도 뼈를 갱신하고(LOD 0 고정) 겉모습 메시가 그 다음에 틱한다. |
| 무기 | 겉모습 메시가 켜져 있으면 `RefreshWeaponVisual`이 리더 소켓(`DefaultWeaponSocket` = `HandGrip_R`)의 뼈에 대응하는 겉모습 뼈(`hand_r`)에, 소켓 변환과 두 기준 자세 차이를 보정한 오프셋으로 붙인다(`GetRetargetedAttach`). 손 방향은 마네킹에 붙였을 때와 같다. |
| 깜빡임 | 피격 무적 깜빡임은 마네킹 `SetVisibility`(자식 전파)라 겉모습 메시·무기도 같이 깜빡인다. 마네킹 숨김은 `SetHiddenInGame`(전파 없음)이라 깜빡임과 섞이지 않는다. |
| 적 뼈 고정 | 슬라임·개미·Swarm08 이동 애니메이션은 루트 모션 없이 뼈를 수평으로 옮겨, 메시가 캡슐 앞으로 나갔다가 반복할 때 되돌아왔다. `FEnemyAnimSet::bLockRootTranslation`(기본 true)이면 `UEnemyAnimInst`가 마지막 자세(몽타주 포함)에서 `LockedBones`(비면 루트 뼈)의 수평 위치를 기준 자세로 되돌린다. `bKeepLockedBoneHeight`(기본 true)면 높이는 그대로. 외부 에셋 원본은 고치지 않는다. |

### 망치 공격 모션·3타 범위 이펙트·적 이름·테스트 레벨 적 다시 배치 (2026-12-12, 사용자 요청, 테스트 033)

| 항목 | 결정 |
| :--- | :--- |
| 망치 모션 | 망치도 창처럼 타별 애니메이션으로 바꿨다(위 "창 공격 모션"). 창 팩 2Hand Pose03의 세 동작을 UE5 마네킹으로 리타깃: 1타 `AS_Player_Hammer_Swing_Mid`(0.67초, 속도 1.1, 판정 0.27·다음 0.36), 2타 `AS_Player_Hammer_Swing_High`(같은 값), 3타 피니시 `AS_Player_Hammer_Swing_VerticalDown`(1.0, 0.30·0.42). 판정 시각은 오른손이 가장 빠른 순간을 애니메이션 데이터에서 뽑은 값이다. 애니메이션은 `Content/RA/Weapon/Hammer/Animation/`(스켈레톤 `SK_Mannequin`, 팩을 참조하지 않는다). 피해·판정 범위·피드백은 그대로. |
| 리타깃 방법 | 에디터를 닫고 `UnrealEditor-Cmd -run=pythonscript`로 IK 리그 두 개(팩 `SK_Mannequin`·`SKM_Manny_Simple`, `ApplyAutoGeneratedRetargetDefinition`·`ApplyAutoFBIK`) + 리타기터(기본 연산·체인 자동 연결)를 임시로 만들어 `IKRetargetBatchOperation::RunBatchRetarget`. 팩과 임시 리그는 끝난 뒤 지웠다(팩 원본은 백업 폴더). 다른 동작이 필요하면 같은 방법으로 만든다. |
| 적 이름 | 메시에 맞춰 표시 이름만 바꿨다: 광산 벌레 → 광산 슬라임, 광석 딱정벌레 → 철갑 개미, 광산 박쥐 → 동굴 날벌레(`AEnemyChar::DisplayName`). 클래스·폴더·`EnemyData` 행 이름(`MineWorm`·`OreBeetle`·`MineBat`)은 내부 ID라 그대로 둔다. |
| 부산물 | 아이템 ID(`Item:DA_Item_BugCarapace`·`OreShell`·`BatFang`)는 그대로, 표시 이름·설명·아이콘만: 슬라임 젤리(`venom_sac_base`)·철갑 개미 등껍질(`spiral_shell_base`)·날벌레 날개(`leathery_wing_base`). 판매가는 그대로. |
| 3타 범위 이펙트 | `FWeaponComboStep::SwingFeedback`(휘두를 때마다, 맞든 안 맞든 판정 시각에 `UComboAttackGA::PlaySwingFeedback`이 재생): 위치 = 판정 범위 가운데의 바닥, 크기 = 판정 범위를 덮는 반지름(`HitRange`/2 + `HitRadius`) ÷ `SwingEffectBaseRadius`(이펙트가 배율 1일 때 반지름, 0이면 맞추지 않음), `bStretchSwingEffect`면 앞뒤·좌우를 따로 맞춘다. 망치 3타 = `NS_Dirt_Explosion_Medium`, 기준 반지름 300(눈대중) → 판정 범위 반지름 180이면 배율 0.6. 맞았을 때만 나던 3타 `ImpactFeedback`의 흙 폭발은 지우고 셰이크만 남겼다. 판정 범위를 바꾸면 이펙트도 따라 커진다. |
| 테스트 레벨 적 | 테스트 레벨에 직접 놓은 적은 메시를 바꾸기 전 인스턴스 값(Gruntling 메시)을 그대로 들고 있어, 새 BP의 슬라임·개미·Swarm08 애니메이션이 다른 스켈레톤에 재생되어 눕거나 누운 채 움직였다. 테스트 032의 적 6마리를 같은 자리에 새 BP로 다시 놓았다. 던전은 적을 클래스로 스폰해 영향이 없다. 테스트 028·031 레벨의 적은 그대로라 같은 문제가 있다(재사용 테스트는 고치지 않는다, 033을 쓴다). |

### 거점 꾸미기 (2026-12-13, 사용자 요청, 테스트 034)

거점 레벨(`Lvl_Town`)을 광산 마을처럼 꾸몄다. 시설 위치·상호작용 범위·튜토리얼 시작 지점·허수아비는 그대로다. 꾸밈 액터는 모두 아웃라이너 `Dressing/<구역>` 폴더(`Forge`·`Storage`·`Shop`·`Depart`·`Border`·`Training`)에 있고, 게임 로직과 무관한 레벨 배치다.

| 항목 | 결정 |
| :--- | :--- |
| 시설 겉모습 | 시설 4개의 원기둥(`Mesh`)은 레벨 인스턴스에서 숨기고(충돌은 그대로 남아 소품 가운데를 막는다) 둘레에 소품을 놓았다. 대장간 = 돌 화로(`NS_TorchFire_Standard` + 주황 빛) + 모루(나무 그루터기 위 엔진 큐브·원뿔, `MI_Town_AnvilMetal`, 모루 메시가 없어 조립) + 작업대(판자 + 나무 다리)·망치·곡괭이·광석 수정, 창고 = 판자 더미·각목 더미·삽·안전모, 상점 = 수정을 올린 판매대·작업등 기둥·판매대 뒤 상점 주인 NPC(`ATownNPCAct`, 겉모습 `SK_CharM_Warrior`, 마네킹 `MM_Idle` 반복), 출정 게시판 = 나무 기둥 두 개 + 판자 게시판 + 횃불. 큰 소품(바위·각목·판자·수정·모루)은 BlockAll로 막는다. 외부 메시 5종(`SM_For_Tro_Rock_S_03`·`SM_Ind_Min_Beam_Square_Wood_Worn_03`·`SM_Ind_Aba_Supplies_Plank_Wood_Worn_01`·`SM_Crystals1`·`SM_Crystals3`)에 단순 충돌이 없어 충돌을 Complex as Simple로 바꿨다(2026-12-13 사용자 승인, `_ExternalAssets` 수정 금지의 예외: 충돌 설정만). 상점 NPC 자리는 숨긴 큐브 하나(`Shop_NPC_Blocker`)로 막는다. 망치·곡괭이·삽·안전모 같은 작은 소품은 막지 않는다. |
| 바닥·둘레·조명 | 바닥 큐브 = `MI_Dungeon_Floor`. 둘레 ±1900에 바위(`SM_For_Tro_Rock_S_03` ×20~30)를 두르고, 그 바깥 ±1990에 숨긴 큐브 벽(`Border_InvisibleWall`, BlockAll)으로 바닥 밖으로 못 나가게 했다. 횃불 기둥 9개·구석 수정 4개. 점광원은 모두 그림자 없음·`Unitless`(던전 장식 빛과 같은 단위, 횃불 6000). 해·하늘·안개는 바꾸지 않았다. |
| 훈련장 표시 | 훈련장 볼륨 범위(X −1800~−200, Y −1900~−700)에 바닥판(큐브 0.02 두께, `MI_Town_TrainingGround` = `MI_Dungeon_Wall` 복제 + 따뜻한 `Tint`, 충돌 없음)과 나무 울타리(기둥 + 가로대, Y −700 변 가운데 440cm 입구 + 횃불 둘), 무기걸이를 놓았다. 이름표는 `AWorldLabelAct`(새 C++ 액터, 화면 공간 `WBP_World_Label`)에 "훈련장". |
| 에셋 | 백업 폴더에서 쓰는 것만 가져와 `_ExternalAssets/OldMine/Assets/Megascans/3D_Assets/`에 두었다: 망치(`His_Med_Tools_Hammer_Metal_Old_01`)·삽·안전모·작업등·판자(`Ind_Aba_Supplies_Plank_Wood_Worn_01`, 약 39MB). 머티리얼 인스턴스 부모는 기존 `M_MS_Default_Material_VT`. 광차·레일은 메시 하나가 70~100MB라 넣지 않았다. |
| 다시 만들기 | 배치는 에디터 파이썬 스크립트로 했다. 수치를 고치려면 레벨에서 `Dressing` 폴더 액터를 직접 옮기면 된다. 거점을 복제해 만든 이전 테스트 레벨(016·019·021·024·026·027)은 예전 모습 그대로다. |

### 던전 성소·표식·계단·귀환 지점 모습 (2026-12-13, 사용자 요청, 테스트 035)

임시 모습(엔진 원뿔·원기둥·색 판)을 외부 에셋 소품으로 바꿨다. 코드의 상태 색(`ReadyColor`·`UsedColor`, `UnsurveyedColor`·`SurveyedColor`, `DownColor`·`UpColor`, `ReturnColor`)은 그대로이고, 새 머티리얼 `M_Dungeon_Glow`(`Content/RA/Dungeon/Marker/`: 파라미터 `Color` → 기본색, `Color` × `GlowStrength`(4) → 발광)가 그 색을 받아 빛난다. 에디터 뷰포트에서는 BeginPlay 전이라 흰색으로 보인다.

| 대상 | 모습 |
| :--- | :--- |
| 룬 성소 `BP_RuneShrineAct` | `Mesh` = 수정 `SM_Crystals1`(받침 칸은 원래 돌, 수정 칸 = `M_Dungeon_Glow`) + 돌 5개 고리(`Deco_Rock*`) + 푸른 점광원. 쓰면 `UsedColor`(회색)로 꺼진다. `ARuneShrineAct::ApplyColor`가 모든 머티리얼 칸에 색을 넣도록 바꿨다(파라미터가 없는 칸은 그대로). |
| 표식 `BP_DungeonMarkAct` | 나무 기둥 + 표지판 판자 + 받침 돌(`Deco_*`, 막음), `Mesh` = 기둥 위 빛나는 구슬(충돌 없음). 조사 전 노랑, 조사 뒤 청록. |
| 계단 `BP_DungeonStairsAct`(새 BP, `Marker/`) | 빛나는 바닥 판(내려감 보라·올라감 청록) + 각목 문틀 + 보라 점광원. `DA_Dungeon_OldMine.StairsClass`. |
| 귀환 지점 `BP_DungeonReturnAct`(새 BP, `Marker/`) | 빛나는 금색 바닥 판 + 각목 문틀 + 양쪽 횃불(`NS_TorchFire_Standard`) + 주황 점광원. `DA_Dungeon_OldMine.ReturnClass`(보스방 귀환 지점도 같다). |

컴포넌트 이름이 `Deco_`로 시작하는 것이 꾸밈이고, 상호작용 범위(`InteractSphere`)는 바꾸지 않았다. 더미 던전(테스트 020)도 같은 BP를 쓴다(표식·성소는 표 행의 `ActorClass`, 계단·귀환은 `DA_Dungeon_Dummy`가 비어 있어 기본 클래스).

### 던전 어둡게·천장·조명 (2026-12-13, 사용자 요청, 테스트 035)

| 항목 | 결정 |
| :--- | :--- |
| 천장 | `ADungeonModuleAct::bBuildCeiling`(기본 false)이면 벽 위(`WallHeight`)에 칸 전체를 덮는 판(`CeilingThickness` 20, 머티리얼 `CeilingMaterial`, 비면 벽 머티리얼)을 놓는다. `bCeilingCastShadow`(기본 false)가 꺼져 있으면 그림자를 만들지 않아 레벨의 해·하늘 빛이 천장을 지나 들어온다. 카메라 채널은 무시하고 내비에 영향이 없다. `BP_DungeonModuleAct_OldMine` = 켬, `MI_Dungeon_Wall`. |
| 천장 등 | 장식 자리 `EDungeonPropPlacement::Center`(칸 가운데 + `Offset`)를 더했다. 옛 광산 모듈 `Props` 맨 끝 = 작업등 `SM_Ind_War_Light_Bulkhead_Metal_Caged_01`(Z 585, ×1.5) + 점광원 20000·반경 2000·따뜻한 색. 모든 칸에 하나. |
| 벽 횃불 | 횃불 장식(`Props[0]`)을 확률 1·칸마다 2~3개·반경 1500·세기 7000으로 늘렸다(막힌 벽이 있는 칸만). |
| 레벨 빛 | `Lvl_OldMine`·테스트 035 레벨: 해(DirectionalLight) 6 → 0.15·푸른 색, SkyLight 1 → 0.08, 무한 범위 `PostProcessVolume`(`Dungeon_PostProcess`) 자동 노출 최소·최대 = 1.5(고정, 밝은 곳·어두운 곳에서 노출이 바뀌지 않게. 처음 −1은 실제 플레이에서 너무 밝았다), 로컬 노출 그림자·하이라이트 대비 1(어두운 곳을 끌어올리지 않게), 비네트 0.6. 밝기를 바꾸려면 이 볼륨의 노출 값(낮을수록 밝다)이나 등·횃불 세기를 고친다. 다른 테스트 레벨은 예전 밝기다. |
| 장식 구조체 | `FDungeonModuleProp` 필드를 `EditAnywhere`로 바꿨다(배열 안 구조체를 에디터 스크립트로 고칠 수 있게. 소유 프로퍼티 `Props`는 그대로 `EditDefaultsOnly`). |

### 던전 오브젝트 풀링과 로딩 화면 (2026-12-13, 사용자 결정, 테스트 036)

층 이동·전투 칸 스폰 때 액터·컴포넌트 생성이 한 프레임에 몰리던 것을 줄이려고, 던전 액터를 지우지 않고 다시 쓴다. 맵·층을 옮길 때는 로딩 화면이 덮고 입력을 잠근다.

| 항목 | 결정 |
| :--- | :--- |
| 풀 | `UObjectPoolSubsys`(월드 서브시스템, 게임 월드만). `IPoolableIntf`를 구현한 액터만 받는다(아니면 `ReleaseActor`가 그냥 지운다). 넣으면 `OnPoolReleased` → 숨김·충돌 끔·액터와 컴포넌트 틱 끔 → `UObjectPoolDS::StorageLocation`(기본 Z −100000)으로 옮긴다. 꺼내면 위치를 옮기고 충돌·보임·틱(클래스 기본값 `bStartWithTickEnabled`)을 되돌린 뒤 `OnPoolAcquired`. BeginPlay는 처음 만들 때 한 번만 돈다. 없으면 새로 만든다(모자란 만큼 풀이 커진다). 스위치 `UObjectPoolDS::bEnablePooling`(프로젝트 설정 > Game > Object Pool). 월드가 바뀌면 풀도 사라진다. |
| 웜업 | `UDungeonDefinitionDA::PoolWarmup`(`FPoolWarmupEntry`: 액터 클래스 + 개수). `ADungeonGridAct::BeginPlay`가 `WarmupAsync`로 나눠 만든 뒤 `BuildDungeon`을 부른다(던전 레벨이 열린 직후, 로딩 화면 아래): 클래스를 먼저 비동기로 불러오고(`RequestAsyncLoad`) 다 오면 프레임마다 `UObjectPoolDS::WarmupFrameBudgetMs`(기본 4ms, 한 프레임 최소 하나)만큼 만든다. 로딩 화면은 웜업이 끝날 때까지(`IsWarmupPending`) 걷히지 않는다. `BuildDungeon` 안의 동기 `Warmup`은 이미 개수가 차 있어 아무것도 하지 않는다(그리드 액터 없이 지을 때만 쓰인다). 거점 레벨에서 만든 액터는 맵을 옮기면 사라지므로 던전 레벨에서 만든다. 웜업 중에는 `IsWarmingUp`이 true라 적이 칸 적 무리에 등록하지 않는다. 모듈은 `OnPoolWarmup`에서 네 변이 막힌 칸(장식 최대 개수, 확률·역할 무시)과 네 변이 금 간 벽인 칸을 한 번씩 지어 컴포넌트를 미리 만든다. |
| 쓰는 곳 | `UDungeonSubsys::SpawnOrAcquire`(풀이 없으면 `SpawnActor` — 에디터 미리보기)로 칸 모듈·계단·귀환 지점·금 간 벽·문·표식·발견물·적을 놓고, 층을 지울 때·문이 열릴 때·벽이 부서질 때·적이 죽고 `DeathLifeSpan`이 지났을 때 `ReleaseOrDestroy`. 보스 소환(`UEnemySummonGA`)도 풀에서 꺼낸다. 이미 풀에 있는 액터는 `CellActors`·`EdgeWalls`의 보이기에서 건너뛴다. |
| 칸 모듈 | `ADungeonModuleAct`는 바닥·벽·천장 상자, 장식 메시·나이아가라·점광원 컴포넌트를 지우지 않고 종류별 배열로 둔다. `BuildModule`이 필요한 만큼 앞에서부터 다시 쓰고(MID도 다시 씀) 남는 것은 숨긴다(상자는 충돌도 끔, 이펙트는 끔). |
| 다시 쓸 때 초기화 | 문·계단·귀환 지점·표식은 스폰 직후 부르던 `Initialize*`가 그대로 상태를 정한다. 성소 = `bUsed` false·준비 색, 넣을 때 3지선다 구독 해제. 금 간 벽 = `bBroken`·경계 초기화 플래그 false, 받은 GE 제거. 적 = `ACombatChar::ResetCombatStateForPool`(어빌리티 취소, 모든 GE·루스 태그 제거 → `DefaultOwnedTags`·능력치 테이블·`StartupEffects` 다시, 방어막 0, 피격 반응 `UHitReactComp::ResetReactState`) → `ApplyEnemyData`(체력 = 최대) → 드롭·연출 기록·하수인·목표 초기화, 캡슐 응답(Pawn·Visibility)을 클래스 기본값으로, 메시 보임, 걷기 → 체력 바 다시 묶기 → 칸 적 무리 등록 → BT 다시 실행. 넣을 때 등록 해제·어빌리티 취소·BT 정지·몽타주 정지·이동 끔. 부여한 어빌리티는 그대로 둔다. |
| 로딩 화면 | `ULoadingScreenSubsys`(게임 인스턴스). `BeginLoading(일)` → `UExpeditionDS::LoadingScreenClass`(`WBP_System_Loading`: 검은 배경 + "불러오는 중...") 위젯을 `LoadingFadeInTime` 동안 덮고 → 다 덮인 화면이 `LoadingCoverFrames` 프레임 그려진 뒤 일(맵 열기·층 짓기)을 실행 → 맵을 옮겼으면 새 맵이 열린 뒤 위젯을 다시 띄움 → `LoadingMinDuration` 뒤 입력을 풀고 `LoadingFadeOutTime` 동안 걷는다. 덮는 동안 `IsInputBlocked`이고 `ARAPC::IsInputLocked`가 이를 본다. 쓰는 곳: `UExpeditionSubsys::OpenLevel`(거점 → 던전, 던전 → 거점), `UDungeonSubsys` 층 이동(`RequestFloorChange` 다음 틱에 덮고 `BuildFloor`). 위젯 클래스가 비면 화면 없이 바로 옮긴다. |
| 이펙트 예열 | `UDungeonDefinitionDA::PrewarmEffects`(나이아가라 소프트 참조 목록)를 웜업과 같이 비동기로 불러오고, 액터를 다 만든 뒤 로딩 화면 아래에서 카메라 앞(`UObjectPoolDS::EffectPrewarmDistance` 400cm)에 한 번씩 띄워 `EffectPrewarmFrames`(4)프레임 뒤 지운다. 처음 그릴 때의 셰이더(PSO) 컴파일·시스템 초기화를 플레이 중(첫 적 사망 등)이 아니라 로딩 화면 동안 치른다. 옛 광산 = 타격·흙 폭발 2종·폭발·벼락·임시 피드백 3종(8개). 새 이펙트를 던전에서 쓰면 이 목록에 더한다. |
| 거점 미리 불러오기 | 던전을 다 지은 뒤 `ADungeonGridAct`가 `UExpeditionSubsys::PreloadTownLevel`을 불러 `UExpeditionDS::TownLevel` 패키지를 `LoadPackageAsync`로 미리 불러 월드를 잡아 둔다(`PreloadedTownWorld`). 귀환할 때 엔진 `LoadMap`이 메모리에 있는 패키지를 찾아 디스크 로드를 건너뛴다. 거점이 열리면(`PostLoadMapWithWorld`) 놓는다. 던전 레벨은 미리 불러오지 않는다(던전이 여러 개면 어느 것을 불러 둘지 알 수 없고 메모리를 차지한다, 사용자 결정). 에디터(PIE)에서는 하지 않는다. |

## 클래스 구조

### 상속 구조

```
ACharacter
└ ACombatChar (abstract, IAbilitySystemInterface)   Character/CombatChar
  ├ APlayerChar (abstract, 3인칭 카메라)               Player/PlayerChar
  ├ AEnemyChar (abstract, 적 공용 기반, 본문 T015)    Enemy/EnemyChar
  └ ATrainingDummyChar (abstract, 훈련장 허수아비: 맞은 뒤 회복) Character/TrainingDummyChar

AAIController
└ AEnemyAIC (적 공용, BehaviorTree 실행)              AI/EnemyAIC

UBTService
└ UEnemyTargetBTS (목표·거리·CanAct·바라보기)          AI/EnemyTargetBTS

UBTTaskNode
├ UEnemyAttackBTT (공격 GA 활성화·종료 대기)          AI/EnemyAttackBTT
└ UEnemyRepositionBTT (둘레 돌기·거리 유지 지점)      AI/EnemyRepositionBTT

AGameModeBase
└ ARAGM                                              Framework/RAGM

AVolume
└ ATrainingZoneVol (거점 훈련장: 전투 입력 켜기·튜토리얼 시작, 본문 T037) Level/TrainingZoneVol

AActor
├ ADungeonGridAct (던전 생성 지점)                    Level/DungeonGridAct
├ ADungeonModuleAct (격자 한 칸, 기본은 큐브 바닥·벽)  Level/DungeonModuleAct
├ ADungeonMarkAct (표식, IInteractIntf)               Level/DungeonMarkAct
├ ACrackedWallAct (금 간 벽, IAbilitySystemInterface) Level/CrackedWallAct
├ ADungeonStairsAct (층 계단, IInteractIntf)          Level/DungeonStairsAct
├ ADungeonReturnAct (1층 입구 귀환 지점, IInteractIntf) Level/DungeonReturnAct
├ ADungeonDoorAct (전투 잠금 문)                       Level/DungeonDoorAct
├ AWorldLabelAct (맵에 세우는 글자: 훈련장 이름표)       Level/WorldLabelAct
├ ATownNPCAct (거점 NPC: 대기 애니메이션 + 겉모습 메시)  Level/TownNPCAct
├ ATownFacilityAct (거점 시설: 창고·대장간·상점·출정, IInteractIntf) Level/TownFacilityAct
├ ARuneShrineAct (룬 성소 발견물, IInteractIntf)      Level/RuneShrineAct
├ AEnemyProjectileAct (적 투사체)                     Enemy/EnemyProjectileAct
├ AEnemyHazardAct (적 바닥 장판: 거미집, 본문 T033)    Enemy/EnemyHazardAct
├ AEnemyTelegraphAct (적 공격 경로 표시, 바닥 평면)        Enemy/EnemyTelegraphAct
├ ALootDropAct (바닥 부산물, 겹침·E로 획득, IInteractIntf) Item/LootDropAct
└ ARuneEffectAct (abstract, 룬 효과 액터 기반)         Rune/RuneEffectAct
  ├ ARuneBurstAct (한 번 터지는 원·부채꼴 범위)        Rune/RuneBurstAct
  ├ ARuneFieldAct (주기 장판)                          Rune/RuneFieldAct
  ├ ARuneKnockbackAct (대상 밀기·충돌 연쇄)            Rune/RuneKnockbackAct
  └ ARuneChainAct (주변 대상 연쇄)                     Rune/RuneChainAct

UActorComponent
├ URuneCombatComp (룬 스택·최초 발동)                 Component/RuneCombatComp
├ UInventoryComp (탐사 배낭·안전 주머니, 본문 T019)    Component/InventoryComp
├ UHitReactComp (피격 반응, ACombatChar 공용)          Component/HitReactComp
└ UEquipmentComp (무기·방어구 적용·소켓 수, 본문 T023)  Component/EquipmentComp

UInterface
├ UInteractIntf / IInteractIntf (조사 키 E 대상)       Interface/InteractIntf
└ UPoolableIntf / IPoolableIntf (오브젝트 풀에서 다시 쓰는 액터) Interface/PoolableIntf

UUserWidget
├ UDungeonMapWdgt (abstract, Tab 지도 화면, 바깥 정보 이벤트 갱신)   Widget/DungeonMapWdgt
├ UDungeonMapInfoWdgt (abstract, 지도 정보 패널, 라벨은 WBP·값만 갱신) Widget/DungeonMapInfoWdgt
├ UDungeonMapGridWdgt (지도 지형, NativePaint)                     Widget/DungeonMapGridWdgt
├ UBackpackWdgt (abstract, 탐사 배낭 화면, 본문 T021)               Widget/BackpackWdgt
├ UInventorySlotWdgt (abstract, 배낭 칸 하나)                       Widget/InventorySlotWdgt
├ UInventoryReplaceWdgt (abstract, 가득 찼을 때 교체 팝업)          Widget/InventoryReplaceWdgt
├ UInventoryDiscardZoneWdgt (abstract, 끌어다 놓으면 버리는 구역)   Widget/InventoryDiscardZoneWdgt
├ UTownScreenWdgt (abstract, 거점 화면, 이벤트 갱신)                Widget/TownScreenWdgt
├ UTownStoredMapEntryWdgt (abstract, 보관 지도 한 장)               Widget/TownStoredMapEntryWdgt
├ UTownDepartEntryWdgt (abstract, 새 지도로 출정 항목)              Widget/TownDepartEntryWdgt
├ URuneChoiceWdgt (abstract, 임시 룬 3지선다 화면)                  Widget/RuneChoiceWdgt
├ URuneSocketSlotWdgt (abstract, 룬 소켓 한 칸, 본문 T024)          Widget/RuneSocketSlotWdgt
├ UWeaponSocketWdgt (abstract, 던전 무기 소켓 표시, 본문 T024)       Widget/WeaponSocketWdgt
├ UTownEquipWdgt (abstract, 거점 장착·영구 룬, 본문 T024)            Widget/TownEquipWdgt
├ UTownEquipEntryWdgt (abstract, 무기·방어구 한 줄, 본문 T024)       Widget/TownEquipEntryWdgt
├ UQuickSlotBarWdgt (abstract, 기본 HUD 퀵슬롯 바, 오른쪽 아래)      Widget/QuickSlotBarWdgt
├ UInteractPromptWdgt (abstract, 상호작용 안내 "E 이름")                  Widget/InteractPromptWdgt
├ UWorldLabelWdgt (abstract, 월드 이름표, 화면 공간 위젯 컴포넌트용)      Widget/WorldLabelWdgt
├ UTownHUDWdgt (abstract, 거점 HUD: 골드·정산 대기, 본문 T027)          Widget/TownHUDWdgt
├ UExpeditionReportWdgt (abstract, 귀환·구출 정산 결과창, 본문 T031)    Widget/ExpeditionReportWdgt
├ UTownFacilityWdgt (abstract, 거점 시설 화면 기반)                  Widget/TownFacilityWdgt
│ ├ UTownStorageWdgt (abstract, 창고 5탭, 본문 T027)                  Widget/TownStorageWdgt
│ ├ UTownDepartWdgt (abstract, 출정·준비물, 본문 T027)                Widget/TownDepartWdgt
│ ├ UTownShopWdgt (abstract, 상점 구매·판매, 본문 T028)               Widget/TownShopWdgt
│ └ UTownForgeWdgt (abstract, 대장간, 본문 T028)                      Widget/TownForgeWdgt
├ UTownStorageRuneWdgt (abstract, 창고 룬 탭, 본문 T027)             Widget/TownStorageRuneWdgt
├ UTownItemGridWdgt (abstract, 거점 아이템 목록: 보기·판매·준비, 본문 T027) Widget/TownItemGridWdgt
├ UTownStorageSlotsWdgt (abstract, 창고 칸: 배낭과 같은 칸·끌어 놓기)    Widget/TownStorageSlotsWdgt
├ UTownItemEntryWdgt (abstract, 아이템 한 줄, 본문 T027)             Widget/TownItemEntryWdgt
├ UTownStoredMapListWdgt (abstract, 보관 지도 목록, 본문 T027)        Widget/TownStoredMapListWdgt
├ UTownShopEntryWdgt (abstract, 상점 진열 한 줄, 본문 T028)          Widget/TownShopEntryWdgt
├ UTownSellEntryWdgt (abstract, 장비·룬 판매 한 줄, 본문 T028)       Widget/TownSellEntryWdgt
├ UTownRecipeEntryWdgt (abstract, 제작식 한 줄, 본문 T028)           Widget/TownRecipeEntryWdgt
├ UTownQuestBoardWdgt (abstract, 출정 게시판 의뢰 목록, 본문 T034)   Widget/TownQuestBoardWdgt
├ UTownQuestEntryWdgt (abstract, 의뢰 한 줄, 본문 T034)              Widget/TownQuestEntryWdgt
├ UQuestTrackerWdgt (abstract, 던전 HUD 의뢰 진행, 본문 T034)        Widget/QuestTrackerWdgt
├ UBossHealthBarWdgt (abstract, 화면 위 보스 체력 바, 본문 T034)     Widget/BossHealthBarWdgt
├ UQuestCompleteWdgt (abstract, 의뢰 완료 화면, 본문 T034)           Widget/QuestCompleteWdgt
├ UTutorialWdgt (abstract, 훈련장 튜토리얼 안내, 본문 T037)         Widget/TutorialWdgt
├ UTownMapGridWdgt (거점 간이 지도, NativePaint)                    Widget/TownMapGridWdgt
├ UCombatHealthBarWdgt (abstract, 플레이어 HUD·적 머리 위 체력 바)     Widget/CombatHealthBarWdgt
├ UDamageNumberWdgt (abstract, 떠오르는 피해 숫자)                   Widget/DamageNumberWdgt
├ URadarWdgt (좌측 상단 레이더, NativePaint)                       Widget/RadarWdgt
├ USystemMenuWdgt (abstract, Esc 시스템 메뉴·조작 안내·설정, 본문 T037) Widget/SystemMenuWdgt
└ URuneChoiceEntryWdgt (abstract, 3지선다 후보 하나)                Widget/RuneChoiceEntryWdgt

APlayerController
├ ARAPC (abstract, WASD·회피·공격 입력, 마우스 조준)  Framework/RAPC
└ ATownPC (abstract, 거점 화면 표시·UI 입력)          Framework/TownPC

UGameplayAbility
├ UComboAttackGA (무기 3연타)                        GAS/Ability/ComboAttackGA
├ UDodgeGA (회피, 무적·쿨다운)                       GAS/Ability/DodgeGA
├ URuneFollowUpGA (abstract, 룬 후속 효과)            GAS/Ability/RuneFollowUpGA
├ UEnemyReactGA (abstract, 적 이벤트 반응 → 자기 GE)   GAS/Ability/EnemyReactGA
├ UItemUseGA (abstract, 소비 아이템 사용, 본문 T020)    GAS/Ability/ItemUseGA
│ ├ UItemEffectGA (abstract, 자기 GE: 회복 물약)        GAS/Ability/ItemEffectGA
│ ├ UItemReturnGA (abstract, 긴급 귀환 부적)            GAS/Ability/ItemReturnGA
│ └ UItemFlareGA (abstract, 탐지 조명탄)                GAS/Ability/ItemFlareGA
└ UEnemyAttackGA (abstract, 적 공격 기반, 시간 판정)    GAS/Ability/EnemyAttackGA
  ├ UEnemyMeleeGA (abstract, 근접 구 스윕)              GAS/Ability/EnemyMeleeGA
  ├ UEnemyChargeGA (abstract, 직선 돌진)                GAS/Ability/EnemyChargeGA
  ├ UEnemyProjectileGA (abstract, 투사체)               GAS/Ability/EnemyProjectileGA
  ├ UEnemyHazardGA (abstract, 바닥 장판, 본문 T033)     GAS/Ability/EnemyHazardGA
  └ UEnemySummonGA (abstract, 적 소환)                  GAS/Ability/EnemySummonGA

UGameplayEffectExecutionCalculation
└ UStatDamageEC (공용 피해 계산)                     GAS/Effect/StatDamageEC

UDragDropOperation
└ UInventorySlotDDO (배낭 칸 끌기: 구역·번호)        Widget/InventorySlotDDO

UPrimaryDataAsset
├ UWeaponDefinitionDA (무기 정의, 에셋 타입 Weapon)  Data/WeaponDefinitionDA
├ UDungeonDefinitionDA (던전 정의, 에셋 타입 Dungeon) Data/DungeonDefinitionDA
├ URuneDefinitionDA (룬 정의, 에셋 타입 Rune)        Data/RuneDefinitionDA
├ UItemDefinitionDA (아이템 정의, 에셋 타입 Item)    Data/ItemDefinitionDA
├ UArmorDefinitionDA (방어구 계열, 에셋 타입 Armor)  Data/ArmorDefinitionDA
├ URecipeDefinitionDA (제작식, 에셋 타입 Recipe, 본문 T026) Data/RecipeDefinitionDA
├ UShopDefinitionDA (상점 진열, 에셋 타입 Shop)       Data/ShopDefinitionDA
├ UQuestDefinitionDA (길드 의뢰, 에셋 타입 Quest)     Data/QuestDefinitionDA
├ UTutorialDefinitionDA (훈련장 튜토리얼 단계)         Data/TutorialDefinitionDA
└ URuneChoicePoolDA (3지선다 후보 풀)                Data/RuneChoicePoolDA

UTickableWorldSubsystem
├ UDungeonSubsys (격자 생성·배치·칸 진입)            Subsystem/DungeonSubsys
└ UCinematicSubsys (전투 중 연출: 정지·도약·포효 시퀀스)  Subsystem/CinematicSubsys

UWorldSubsystem
├ URuneChoiceSubsys (임시 룬 3지선다 요청·확정)       Subsystem/RuneChoiceSubsys
├ UEnemyEncounterSubsys (칸별 적 무리·전투 보상)       Subsystem/EnemyEncounterSubsys
├ UEnemyTelegraphSubsys (적 공격 경로 표시 스폰·제거)  Subsystem/EnemyTelegraphSubsys
├ UHitStopSubsys (전역 시간 배율 히트 스톱)            Subsystem/HitStopSubsys
├ UFeedbackSubsys (셰이크·나이아가라·사운드 피드백, 본문 T036) Subsystem/FeedbackSubsys
├ UTutorialSubsys (훈련장 튜토리얼 진행, 본문 T037)     Subsystem/TutorialSubsys
└ UObjectPoolSubsys (던전 액터 오브젝트 풀·웜업)          Subsystem/ObjectPoolSubsys

UGameInstanceSubsystem
├ UExpeditionSubsys (출정·귀환·지도 판매/보관·골드)   Subsystem/ExpeditionSubsys
├ UTownSubsys (거점 경제: 보관함·해금·제작·상점·준비물·룬 해금률, 본문 T026·T030) Subsystem/TownSubsys
├ USaveSubsys (자동 저장·불러오기, 슬롯 1개, 본문 T030)          Subsystem/SaveSubsys
├ UQuestSubsys (의뢰 진행·완료·의뢰 완료금)                       Subsystem/QuestSubsys
├ UGameOptionSubsys (플레이어 옵션: 카메라 셰이크, GameUserSettings.ini) Subsystem/GameOptionSubsys
├ ULoadingScreenSubsys (로딩 화면·입력 잠금: 맵 이동·층 이동) Subsystem/LoadingScreenSubsys
└ UProfileRunSubsys (개발용 자동 프레임 측정 RA.ProfileRun, Shipping 제외) Subsystem/ProfileRunSubsys

USaveGame
└ URASG (저장 파일: FTownState + 정산 대기 지도)       Save/RASG

UDeveloperSettings
├ UExpeditionDS (거점 레벨·출정 던전·시작 골드·보관함 크기)  Data/ExpeditionDS
├ UEquipmentDS (등급 테이블·새 게임 지급 장비, 본문 T023)    Data/EquipmentDS
├ UTownDS (판매 비율·준비 칸·시작 해금 룬·시험 아이템)       Data/TownDS
└ UObjectPoolDS (오브젝트 풀 스위치·보관 위치)               Data/ObjectPoolDS

FTableRowBase
├ FDungeonGridPresetRow (격자 프리셋)               Data/DungeonDefinitionDA
├ FDungeonMarkRow (표식)                            Data/DungeonDefinitionDA
├ FDungeonSpawnRow (적·발견물)                      Data/DungeonDefinitionDA
├ FEnemyDataRow (적 한 종의 수치)                   Data/EnemyDataRow
├ FEnemyDropRow (적 부산물 드롭)                    Data/EnemyDropRow
├ FEquipmentGradeRow (장비 등급)                    Data/EquipmentData
└ FRuneUnlockRow (룬 제작법 해금률 증가량)           Data/RuneUnlockRow

구조체
FDungeonLayout · FDungeonCell · FDungeonPlacement · FDungeonMapRecord · FDungeonFloorRecord · FDungeonEdgeKey   Data/DungeonLayout
FDungeonFloorDef                                      Data/DungeonDefinitionDA
FDungeonModuleProp (EDungeonPropPlacement)            Level/DungeonModuleAct
FRuneHookEffect · FRuneSetByCaller · FRuneStackLevel · FRunePassiveEffect (ERuneEffectTarget · ERuneSpawnLocation)  Data/RuneDefinitionDA
FRuneChoiceEntry                                      Data/RuneChoicePoolDA
FRuneChoiceRequest                                    Subsystem/RuneChoiceSubsys
FRuneEffectContext                                    Rune/RuneEffectAct
FMapValuation · FStoredMap · FTownState · FExpeditionLaunch · FExpeditionResult · FRuneUnlockChange · FExpeditionReport   Data/ExpeditionData
FItemStack · FInventorySnapshot (EInventorySection)   Data/InventoryData
FWeaponInstance · FArmorInstance (EEquipmentGrade)    Data/EquipmentData
FArmorGradeEffect                                     Data/ArmorDefinitionDA
ERecipeOutputType                                     Data/RecipeDefinitionDA
FShopEntry                                            Data/ShopDefinitionDA
ECraftBlockReason                                     Subsystem/TownSubsys
FQuestConditionState (EQuestConditionKind)            Data/QuestDefinitionDA
ETownItemSource · ETownItemAction · FTownItemCategoryTab   Widget/TownItemGridWdgt
ERuneSocketState                                      Widget/RuneSocketSlotWdgt
EItemCategory                                         Data/ItemDefinitionDA
FEnemyAttackEffect                                    GAS/Ability/EnemyAttackGA
FEnemySummonEntry                                     GAS/Ability/EnemySummonGA
FImpactFeedback                                       Data/FeedbackData
FEnemyHealthCinematic                                 Data/CinematicData
FEnemyAnimSet                                         Data/EnemyAnimSet
FTutorialStep                                         Data/TutorialDefinitionDA
FEnemyEncounterKey                                    Subsystem/EnemyEncounterSubsys
EEnemyRepositionMode                                  AI/EnemyRepositionBTT
namespace RACombat (IsSameTeam · IsValidAttackTarget) GAS/RACombatUtils

UAnimInstance
├ UEnemyAnimInst (적 공용 네이티브 애님: 대기·이동·사망 + 슬롯)  Animation/EnemyAnimInst
└ URetargetPoseAnimInst (리더 메시 포즈 → 다른 스켈레톤)    Animation/RetargetPoseAnimInst

USkeletalMeshComponent
└ URetargetMeshComp (겉모습 메시: 리더 포즈를 따름)        Component/RetargetMeshComp

UAnimNotify
└ UComboEventAN (몽타주 → GameplayEvent)            Animation/ComboEventAN

UAttributeSet
└ UStatAttrSet                                       GAS/StatAttrSet
```

### 블루프린트 연결 현황 (2026-11-24, T002 완료 후 에디터 MCP로 확인)

| 블루프린트 | 부모 클래스 | 설정 |
| :--- | :--- | :--- |
| `/Game/RA/Framework/GM_Default` | `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`. `DefaultEngine.ini`의 `GlobalDefaultGameMode` |
| `/Game/RA/Player/BP_PlayerChar` | `APlayerChar` | 메시 `SKM_Manny_Simple` + `ABP_Unarmed`(숨김, 애니메이션만), `RetargetMesh` = `SK_CharM_Forge`(BoneMap spine_02→03·spine_03→05), `InitStatsTable` = `DT_Player_InitStats`, `DefaultOwnedTags` = `Team.Player`, `StartupAbilities` = `GA_Player_HammerCombo`·`GA_Player_Dodge`, `EquippedWeapon` = `DA_Weapon_Hammer`, `RuneCombatComp.BaseRunes` = `DA_Rune_Break`, `HitReactComp`(히트 스톱 0.08초·배율 0.05, 무적 0.65초(T039)·깜빡임 0.08초, 경직·밀림 0, 몽타주 비움) |
| `/Game/RA/Player/PC_Player` | `ARAPC` | `IMC_Player`, `IA_Move`·`IA_Look`(Mouse XY)·`IA_Dodge`·`IA_Attack`·`IA_Interact`(E)·`IA_Map`(Tab)·`IA_MapFloor`(Axis1D: 마우스 휠, ↑, ↓(Negate)), `MapWidgetClass` = `WBP_Dungeon_Map`, `RuneChoiceWidgetClass` = `WBP_Rune_Choice`, `HUDWidgetClasses` = `WBP_HUD_BossBar`·`WBP_HUD_PlayerHealth`·`WBP_HUD_Radar`, `LookAction` = `IA_Look` |
| `/Game/RA/UI/Map/WBP_Dungeon_MapGrid` | `UDungeonMapGridWdgt` | 기본값(위젯 트리 없음, 지형은 C++ `NativePaint`가 그린다) |
| `/Game/RA/UI/Map/WBP_Dungeon_MapInfo` | `UDungeonMapInfoWdgt` | `VerticalBox`(줄 간격 6): 제목 `HorizontalBox`(18 굵게, `DungeonNameValue` · `FloorNameValue` (`FloorNumberValue`/`NumFloorsValue`) `CurrentFloorMark`["· 현재 층", 11], `MapSeedSpacer`(Fill) 뒤 오른쪽 위 구석에 "MapSeed" `MapSeedValue`(8, 회색)), 요약 `HorizontalBox`(11, `FloorStatsPanel`["이 층" 방문한 칸 `FloorCellsValue` 조사한 표식 `FloorMarksValue`/`FloorMarkTotalValue`] "전체" 방문한 칸 `TotalCellsValue` 조사한 표식 `TotalMarksValue` 부순 벽 `OpenedWallsValue`), 값어치 `HorizontalBox`(11, "지도 값어치" `TotalGoldValue`G (칸 `CellGoldValue` + 표식 `MarkGoldValue` + 벽 `WallGoldValue`)). 라벨은 `Label_*` 고정 TextBlock(회색), 값 TextBlock 기본 문구는 `{던전 이름}` 같은 자리 표시(런타임에 C++가 덮어쓴다). `FloorFallbackFormat` 기본값 |
| `/Game/RA/UI/Backpack/WBP_Inventory_Slot` | `UInventorySlotWdgt` | 64×64, `Icon`·`NameText`·`CountText`·`SelectedFrame`(아이콘이 없는 동안 이름으로 구분), `DragVisualClass` = 자신. T022에서 `WBP_Backpack_Slot`을 대체(삭제) |
| `/Game/RA/UI/Backpack/WBP_Inventory_DiscardZone` · `WBP_Inventory_Replace` | 버리기 영역 · 교체 팝업 | 버리기 영역은 `WBP_Dungeon_Map`의 `MapOverlay` 맨 위(드래그해 놓으면 파기, `HighlightFrame`). 교체 팝업은 `NewItemNameText`·`SlotContainer`·`CancelButton`, `PC_Player.ReplaceWidgetClass` |
| `/Game/RA/Item/Byproduct/DA_Item_*` · `Consumable/DA_Item_*` | `UItemDefinitionDA` | 부산물 5종(슬라임 젤리 10G·철갑 개미 등껍질 18G·날벌레 날개 7G·거미 다리 8G·질긴 거미줄 14G), 소비템 3종(회복 물약 퀵슬롯 1·조명탄 2·귀환 부적 3). 적 드롭 CSV의 `ItemId` = `Item:DA_Item_<이름>` |
| `/Game/RA/Item/Consumable/GE_Item_HealPotion` · `GA_Item_*` | `UGameplayEffect` · `UItem*GA` | 회복 물약 GE: Instant, `Healing` AddBase = `MaxHealth`(Target) × `CT_Item_Stat` `HealPotion.HealRatio`(열 = 등급 레벨 1/2/3: 0.4/0.6/0.85, 원본 `Data/Item/Stat.csv`, 물약 DA 셋 `DA_Item_HealPotion`·`_Mid`·`_High`의 `UseAbilityLevel`). 조명탄·귀환 부적 GA는 던전이 있을 때만 쓸 수 있다 |
| `/Game/RA/Player/Input/IA_QuickSlot1~3` | `UInputAction` | `IMC_Player` 키 1·2·3, `PC_Player.QuickSlotActions` |
| `/Game/RA/Player/Input/IA_CloseUI` | `UInputAction` | `IMC_Player` Esc, `PC_Player.CloseUIAction`. `bTriggerWhenPaused` = true(`IA_Map`도 true: 3지선다·교체 팝업이 게임을 멈춘 동안에도 받는다) |
| `/Game/RA/Test/014_RoomLock/*` | 테스트 014 | `Lvl_Test_RoomLock`(`Lvl_OldMine` 복제, 출정 없이 Play하면 그리드 액터 설정 = 무작위 MapSeed), `GM_Test_RoomLock`(`GM_Default` 복제: `BP_PlayerChar`·`PC_Player`). 전투 잠금 설정은 `DA_Dungeon_OldMine` 기본값(켜짐, 250cm, 기본 문) |
| `/Game/RA/UI/HUD/WBP_HUD_QuickSlotBar` | `UQuickSlotBarWdgt` | `RootCanvas` → `SlotContainer`(HorizontalBox, 앵커·정렬 오른쪽 아래, 여백 24, 자동 크기). `SlotWidgetClass` = `WBP_Inventory_Slot`(칸 왼쪽 위 `KeyText` 1·2·3). `PC_Player.QuickSlotBarClass`. 배낭 화면(`WBP_Backpack`)에도 `QuickSlotTitle`·`QuickSlotContainer` 줄이 있다 |
| `/Game/RA/Test/013_Backpack/*` | 테스트 013 | `Lvl_Test_Backpack`(`Lvl_Test_MineEnemies` 복제, 적 5종 재배치), `GM_Test_Backpack`(Pawn `BP_Test_Backpack_Player` = `BP_PlayerChar` 자식, `InventoryComp.TestStartingItems` 회복 물약 2·조명탄 1·귀환 부적 1; PC `PC_Player`) |
| `/Game/RA/UI/Backpack/WBP_Backpack` | `UBackpackWdgt` | `Border` → `VerticalBox`(제목·`SlotContainer`·안전 주머니 제목·`SafePouchContainer`·`PlaceholderText`), `SlotWidgetClass` = `WBP_Inventory_Slot`, 선택 칸 정보 `SelectedNameText`·`SelectedDescriptionText`·`UseButton`·`MoveButton`·`DiscardButton`(T022) |
| `/Game/RA/UI/Map/WBP_Dungeon_Map` | `UDungeonMapWdgt` | `Border` → `HorizontalBox`(왼쪽 `VerticalBox`: `MapInfo`(`WBP_Dungeon_MapInfo`)·`FloorHintText`(11, "↑ / ↓ · 마우스 휠: 층 넘겨 보기")·`Overlay`[`MapGrid`(`WBP_Dungeon_MapGrid`)·`NoDungeonNotice`(18, 기본 Collapsed)·`UnvisitedFloorNotice`(18, 기본 Collapsed)], 가운데 `Spacer(24)`, 오른쪽 `SizeBox(320)` → `Backpack`(`WBP_Backpack`)) |
| `/Game/RA/Dungeon/Mark/BP_DungeonMarkAct` | `ADungeonMarkAct` | 기본값(엔진 원기둥, 조사 반경 250). `DT_Dungeon_OldMine_Mark` 모든 행의 `ActorClass` |
| `/Game/RA/Rune/CT_Rune_Stack` | `UCurveTable` | 룬 6종 중첩별 수치(보간 Constant, 열 1/2/3). 원본 CSV는 `Content/RA/Data/Rune/Stack.csv` |
| `/Game/RA/Rune/Break/DA_Rune_Break` | `URuneDefinitionDA` | `Rune.Break`(파쇄), 최대 3중첩. 훅 `ComboFinisherHit`: ① `GE_Rune_Break_FinisherDamage`(`DamageMultiplier` = `Break.FinisherDamage` × 3타 배율, 대상 `Team.Enemy`) ② `GE_Rune_Break_WallBreak` + 동적 태그 `Effect.CrackedWall.Break`(조건 없음) ③ 3중첩 `BP_Rune_Break_Shockwave`(Owner 위치, `Break.ShockwaveDamage`). 2·3중첩 `GrantedEffects` = `GE_Rune_Break_FinisherSpeed`(`Break.FinisherSpeedBonus`) |
| `/Game/RA/Rune/Break/GE_Rune_Break_FinisherSpeed` | `UGameplayEffect` | Infinite, `FinisherAttackSpeed` Add = `SetByCaller.Magnitude` |
| `/Game/RA/Rune/Break/BP_Rune_Break_Shockwave` | `ARuneBurstAct` | `GE_Combat_Damage`, 반경 `Break.ShockwaveRadius`, 부채꼴 반각 45°, 대상 `Team.Enemy` |
| `/Game/RA/Rune/Guard/DA_Rune_Guard` | `URuneDefinitionDA` | `Rune.Guard`(수호), 최대 3중첩. 훅 `RoomEnter` → Self `GE_Rune_Guard_Shield`. 2중첩 `GrantedAbilities` = `GA_Rune_Guard_ShieldBurst`. 3중첩 `GrantedAbilities` = `GA_Rune_Guard_ShieldBurst`·`GA_Rune_Guard_ShieldRegen`, `GrantedEffects` = `GE_Rune_Guard_StaggerResist` |
| `/Game/RA/Rune/Guard/GE_Rune_Guard_Shield` | `UGameplayEffect` | Instant, `Shield` Override = `MaxHealth`(Target) × `Guard.ShieldRatio` |
| `/Game/RA/Rune/Guard/GE_Rune_Guard_StaggerResist` | `UGameplayEffect` | Infinite, 진행 중 요건 Require `State.Shielded`, 부여 태그 `State.StaggerResist` |
| `/Game/RA/Rune/Guard/BP_Rune_Guard_ShieldBurst` | `ARuneBurstAct` | `GE_Combat_Damage`, 반경 `Guard.BurstRadius`, 원형, 대상 `Team.Enemy` |
| `/Game/RA/Rune/Guard/GA_Rune_Guard_ShieldBurst` | `URuneFollowUpGA` | 트리거 `Event.Stat.ShieldBroken`, `BP_Rune_Guard_ShieldBurst` 스폰(`SetByCaller.Damage` = `Guard.BurstDamageRatio` × 방어막 최고치) |
| `/Game/RA/Rune/Guard/GA_Rune_Guard_ShieldRegen` | `URuneFollowUpGA` | 트리거 `Event.Stat.ShieldBroken`, `Delay` = `Guard.RegenDelay`(리셋 `Event.Stat.Damaged`), `MaxActivations` 1(초기화 `Event.Rune.RoomEnter`), Self `GE_Rune_Guard_Shield` |
| `/Game/RA/Rune/Fire/DA_Rune_Fire` | `URuneDefinitionDA` | `Rune.Fire`(불꽃), 최대 3중첩. 훅 `BasicHit`·`ComboFinisherHit`(대상 `Team.Enemy`) → `GE_Rune_Fire_Burn`(`Fire.BurnDuration`·`Fire.BurnDamage`) + `BP_Rune_Fire_Field`(HookTarget). 3중첩 `EnemyKill`(대상 `Team.Enemy`·`Status.Burn`) → `BP_Rune_Fire_Explosion`(`Fire.ExplosionDamage`) |
| `/Game/RA/Rune/Fire/GE_Rune_Fire_Burn` | `UGameplayEffect` | HasDuration(`SetByCaller.Duration`), 주기 `Fire.BurnPeriod`, Execution `UStatDamageEC`, 부여 태그 `Status.Burn`, 대상 기준 1중첩·시간 갱신, 에셋 태그(Asset Tags 컴포넌트) `Effect.Hit.NoReact`(피격 반응 없음) |
| `/Game/RA/Rune/Fire/BP_Rune_Fire_Field` | `ARuneFieldAct` | `GE_Rune_Fire_Burn`, 반경 `Fire.FieldRadius`, 지속 `Fire.FieldDuration`, 주기 0.5초, 동시 최대 3개, 대상 `Team.Enemy`, `OnFieldSized` 디버그 구(주황, 2초) |
| `/Game/RA/Rune/Fire/BP_Rune_Fire_Explosion` | `ARuneBurstAct` | `GE_Combat_Damage`, 반경 `Fire.ExplosionRadius`, 원형, 대상 `Team.Enemy` |
| `/Game/RA/Rune/Gust/DA_Rune_Gust` | `URuneDefinitionDA` | `Rune.Gust`(돌풍), 최대 3중첩. 훅 `ComboFinisherHit`(대상 `Team.Enemy`) → `BP_Rune_Gust_Knockback`(HookTarget, `Gust.CollisionDamage`) |
| `/Game/RA/Rune/Gust/BP_Rune_Gust_Knockback` | `ARuneKnockbackAct` | 거리 `Gust.Distance`, 시간 `Gust.Duration`, 연쇄 깊이 `Gust.MaxChainDepth`, 적·벽 충돌 `GE_Combat_Damage`, 벽 배율 `Gust.WallMultiplier`, 대상 `Team.Enemy` |
| `/Game/RA/Rune/Lightning/DA_Rune_Lightning` | `URuneDefinitionDA` | `Rune.Lightning`(벼락), 최대 3중첩. 훅 `ComboFinisherHit`(대상 `Team.Enemy`) → ① `GE_Rune_Lightning_Stun`(`Lightning.StunDuration`) ② 3중첩 `BP_Rune_Lightning_Chain`(HookTarget, `Lightning.ChainDamage`) |
| `/Game/RA/Rune/Lightning/GE_Rune_Lightning_Stun` | `UGameplayEffect` | HasDuration(`SetByCaller.Duration`), 부여 태그 `Status.Stun`, 대상 기준 1중첩·시간 갱신, 에셋 태그(Asset Tags 컴포넌트) `Effect.Hit.NoReact`(피격 반응 없음) |
| `/Game/RA/Rune/Lightning/BP_Rune_Lightning_Chain` | `ARuneChainAct` | `GE_Combat_Damage`, 반경 `Lightning.ChainRadius`, 최대 대상 `Lightning.ChainTargets`, 대상 `Team.Enemy` |
| `/Game/RA/Rune/Vampire/DA_Rune_Vampire` | `URuneDefinitionDA` | `Rune.Vampire`(흡혈), 최대 3중첩. 훅 ① `EnemyKill` → Self `GE_Rune_Vampire_KillHeal` ② 3중첩 `ComboFinisherHit`(주인 `Status.BloodCharge`) → `GE_Combat_Damage`(`Vampire.BloodDamage` × 3타 배율) ③ 3중첩 `ComboFinisherHit`(주인 `Status.BloodCharge`) → Self `GE_Rune_Vampire_BloodConsume` ④ `ComboFinisherHit` → Self `GE_Rune_Vampire_HitHeal`(모두 대상 `Team.Enemy`). 3중첩 `GrantedAbilities` = `GA_Rune_Vampire_BloodCharge` |
| `/Game/RA/Rune/Vampire/GE_Rune_Vampire_KillHeal` | `UGameplayEffect` | Instant, `Healing` Add = `MaxHealth`(Target) × `Vampire.KillHealRatio` |
| `/Game/RA/Rune/Vampire/GE_Rune_Vampire_HitHeal` | `UGameplayEffect` | Instant, `Healing` Add = `MaxHealth`(Target) × `Vampire.HitHealRatio` |
| `/Game/RA/Rune/Vampire/GE_Rune_Vampire_BloodCharge` | `UGameplayEffect` | Infinite, 부여 태그 `Status.BloodCharge`, 대상 기준 1중첩 |
| `/Game/RA/Rune/Vampire/GA_Rune_Vampire_BloodCharge` | `URuneFollowUpGA` | 트리거 `Event.Stat.Overheal`, Self `GE_Rune_Vampire_BloodCharge` |
| `/Game/RA/Rune/Vampire/GE_Rune_Vampire_BloodConsume` | `UGameplayEffect` | Instant, `RemoveOtherGameplayEffect`: 부여 태그 `Status.BloodCharge`를 가진 GE 제거 |
| `/Game/RA/Dungeon/CrackedWall/BP_CrackedWallAct` | `ACrackedWallAct` | 기본값(큐브 50×500×250, 주황). `DA_Dungeon_OldMine.CrackedWallClass` |
| `/Game/RA/Test/004_RuneBreakWall/GM_Test_RuneBreakWall` | `ARAGM` | `Lvl_Test_RuneBreakWall` Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/004_RuneBreakWall/Lvl_Test_RuneBreakWall` | (레벨) | `Lvl_Test_MapSurvey` 복제. `MapSeedOverride` 12345(층 구조 이후: 1층 입구 칸의 북쪽 변이 금 간 벽) |
| `/Game/RA/Test/005_DungeonFloors/GM_Test_DungeonFloors` | `ARAGM` | `Lvl_Test_DungeonFloors` Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/005_DungeonFloors/Lvl_Test_DungeonFloors` | (레벨) | `Lvl_Test_MapSurvey` 복제. `MapSeedOverride` 12345(1층 4×4 → 2층 4×4(경계석) → 보스층) |
| `/Game/RA/Test/003_MapSurvey/GM_Test_MapSurvey` | `ARAGM` | `Lvl_Test_MapSurvey` Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/003_MapSurvey/Lvl_Test_MapSurvey` | (레벨) | `Lvl_Test_DungeonGrid` 복제. `MapSeedOverride` 12345(표식 4개) |
| `/Game/RA/Player/GAS/GA_Player_HammerCombo` | `UComboAttackGA` | 기본값 |
| `/Game/RA/Player/GAS/GA_Player_Dodge` | `UDodgeGA` | 400 / 0.25초 / 쿨다운 0.8초, 쿨다운 GE `GE_Player_DodgeCooldown`(`Cooldown.Dodge` 부여, 시간은 `SetByCaller.Duration`) |
| `/Game/RA/Combat/GE_Combat_Damage` | `UGameplayEffect` | Instant, Execution `UStatDamageEC` |
| `/Game/RA/Weapon/Hammer/DA_Weapon_Hammer` | `UWeaponDefinitionDA` | 몽타주 없음(2026-12-12부터 타별 애니메이션 `AS_Player_Hammer_Swing_Mid`·`_Swing_High`·`_Swing_VerticalDown`, 위 "망치 공격 모션·3타 범위 이펙트·적 이름"; `AM_Player_HammerCombo`는 남아 있으나 쓰지 않는다), 피해 GE `GE_Combat_Damage`, 타별 밀림 배율 `PushScale` 1.0 / 1.0 / 2.0(3타 피니시만 두 배) |
| `/Game/RA/Test/001_PlayerMoveCombo/GM_Test_PlayerMoveCombo` | `ARAGM` | 테스트 레벨 Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/001_PlayerMoveCombo/BP_Test_PlayerMoveCombo_Dummy` | `ACombatChar` | 허수아비. 체력 100, 이동 속도 0 |
| `/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine` | `UDungeonDefinitionDA` | `MapSeed` 0, `CellSize` 1600, `DungeonLevel` = `Lvl_OldMine`, `ReturnClass` 비움(기본 귀환 지점), `GridPresetTable` = `DT_Dungeon_OldMine_GridPreset`(T003: `WindingShaft` 5·`BranchingTunnels` 3·`LoopedChambers` 2, 층 구조 이후 모두 4×4, 칸 10~14), `MarkTable` = `DT_Dungeon_OldMine_Mark`(필수 `BoundaryStone`, 선택 `OldMinecart`·`CollapsedShaft`·`ExposedOreVein`·`SpiderNestSign`·`PilgrimRelief`), `Floors` = 1층·2층(기본 테이블, 경계석은 2층)·보스층(`DT_Dungeon_OldMine_BossGridPreset` `BossArena` 2×1), `StairsClass` 비움(기본 계단), `EnemyTable` = `DT_Dungeon_OldMine_Enemy`(벌레 3·딱정벌레 2·박쥐 2·거미 2·거미줄 거미 1, 원본 `Content/RA/Data/01_OldMine/Enemy.csv`), `DiscoveryTable` = `DT_Dungeon_OldMine_Discovery`(`RuneShrine` → `BP_RuneShrineAct`, 비중 1, 원본 `Content/RA/Data/01_OldMine/Discovery.csv`), `RuneChoicePool` = `DA_RuneChoicePool_OldMine`, `Modules` = 역할 4종 모두 `ADungeonModuleAct`(방: Chamber·Required), 판매가 칸 5 / 표식 25 / 부순 벽 15(`GoldPerOpenedWall`), `bKeepOpenedWallsInMap` = true. 원본 CSV는 `Content/RA/Data/01_OldMine/` |
| `/Game/RA/Dungeon/OldMine/Lvl_OldMine` | (레벨) | `Lvl_Test_DungeonFloors` 복제. GameMode Override 비움(전역 `GM_Default` 사용), 그리드 액터 `MapSeedOverride` = 0, `bUseExpeditionLaunch` = true, `NavMeshBoundsVolume`(중심 (2400, 2400, 0), 크기 8000×8000×1000) |
| `/Game/RA/UI/Town/WBP_Town_StoredMapEntry` | `UTownStoredMapEntryWdgt` | `HorizontalBox`(`InfoText`·`DepartButton`["이 지도로 출정"]·`SellButton`["판매"]) |
| `/Game/RA/UI/Town/WBP_Town_DepartEntry` | `UTownDepartEntryWdgt` | `DepartButton` → `LabelText` |
| `/Game/RA/UI/Town/WBP_Town_Screen` | `UTownScreenWdgt` | `Border` → `ScrollBox` → `VerticalBox`(제목·`GoldText`·`PendingSection`[`PendingText`·`SellPendingButton`·`StorePendingButton`·`StorageFullNotice`]·`EmptyStorageNotice`·`StoredMapList`·`DepartList`), `StoredMapEntryClass` = `WBP_Town_StoredMapEntry`, `DepartEntryClass` = `WBP_Town_DepartEntry` |
| `/Game/RA/Town/PC_Town` | `ATownPC` | `TownScreenClass` = `WBP_Town_Screen` |
| `/Game/RA/Town/GM_Town` | `ARAGM` | `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town` |
| `/Game/RA/Town/Lvl_Town` | (레벨) | `Lvl_Test_DungeonGrid` 복제 후 `ADungeonGridAct` 삭제. GameMode Override = `GM_Town` |
| `/Game/RA/Test/006_ExpeditionLoop/GM_Test_ExpeditionLoop` | `ARAGM` | `Lvl_Test_ExpeditionLoop` Override. `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`(재사용) |
| `/Game/RA/Test/006_ExpeditionLoop/Lvl_Test_ExpeditionLoop` | (레벨) | `Lvl_Town` 복제. GameMode Override = `GM_Test_ExpeditionLoop` |
| `/Game/RA/Test/007_UIWidgetRefresh/GM_Test_UIWidgetRefresh` | `ARAGM` | `Lvl_Test_UIWidgetRefresh` Override. `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`(재사용) |
| `/Game/RA/Test/007_UIWidgetRefresh/Lvl_Test_UIWidgetRefresh` | (레벨) | `Lvl_Test_ExpeditionLoop` 복제. GameMode Override = `GM_Test_UIWidgetRefresh` |
| `/Game/RA/Test/008_OpenedWallKeep/GM_Test_OpenedWallKeep` | `ARAGM` | `GM_Test_ExpeditionLoop` 복제. `Lvl_Test_OpenedWallKeep` Override. `DefaultPawnClass` = None, `PlayerControllerClass` = `PC_Town`(재사용) |
| `/Game/RA/Test/008_OpenedWallKeep/Lvl_Test_OpenedWallKeep` | (레벨) | `Lvl_Test_ExpeditionLoop` 복제. GameMode Override = `GM_Test_OpenedWallKeep`. 거점에서 출정 → 벽 파괴 → 보관 → 재출정 확인용 |
| `/Game/RA/Test/009_RuneEffects/DT_Test_RuneEffects_DummyStats` | `UDataTable` (`AttributeMetaData`) | `DT_Test_PlayerMoveCombo_DummyStats` 복제. `StatAttrSet.MaxHealth`·`Health` = 2000 |
| `/Game/RA/Test/009_RuneEffects/BP_Test_RuneEffects_Dummy` | `ACombatChar` | `BP_Test_PlayerMoveCombo_Dummy` 복제. `InitStatsTable` = `DT_Test_RuneEffects_DummyStats`, `DefaultOwnedTags` = `Team.Enemy`, 이동 속도 0 |
| `/Game/RA/Test/009_RuneEffects/BP_Test_RuneEffects_Player` | `BP_PlayerChar` | `RuneCombatComp.BaseRunes` = `DA_Rune_Break` ×3 (Details에서 교체 시험용) |
| `/Game/RA/Test/009_RuneEffects/GM_Test_RuneEffects` | `ARAGM` | `DefaultPawnClass` = `BP_Test_RuneEffects_Player`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `/Game/RA/Test/009_RuneEffects/Lvl_Test_RuneEffects` | (레벨) | `Lvl_Test_DungeonGrid` 복제. GameMode Override = `GM_Test_RuneEffects`. 입구 칸(원점)에 `BP_Test_RuneEffects_Dummy` 5개 배치(정면 300 지점 3개 150 간격, 서쪽 벽 -Y 200 거리 1개, 단독 1개) |
| `/Game/RA/UI/Rune/WBP_Rune_ChoiceEntry` | `URuneChoiceEntryWdgt` | `SizeBox`(폭 260) → `Button`(`SelectButton`, 좌우 여백 8) → `VerticalBox`(`CardContent`, 여백 12): `Image`(`Icon`, 64×64) · `TextBlock`(`NameText`, 20 굵게) · `TextBlock`(`StackText`, 12 회색) · `TextBlock`(`DescriptionText`, 13 줄바꿈). `StackFormat` 기본값 |
| `/Game/RA/UI/Rune/WBP_Rune_Choice` | `URuneChoiceWdgt` | `Border`(배경 0,0,0,0.6, 가운데 정렬) → `VerticalBox`: `TextBlock` "임시 룬을 하나 고르세요"(24 굵게) · `HorizontalBox`(`ChoiceContainer`) · `HorizontalBox`(`RerollRow`) → `Button`(`RerollButton`) → `HorizontalBox`(`RerollLabelRow`: `Label_Reroll` "새로고침 (" · `RerollCountValue` · `Label_RerollSlash` "/" · `RerollMaxValue` · `Label_RerollClose` ")", 16 굵게) · `VerticalBox`(`ReplacePanel`, 기본 Collapsed: 안내 2줄 · `ReplaceSlotContainer` · `ReplaceBackButton`["다른 후보 고르기"] · `ReplaceCancelButton`["취소 (성소는 남음)"]). `EntryWidgetClass` = `WBP_Rune_ChoiceEntry`, `ReplaceSlotClass` = `WBP_Rune_SocketSlot` |
| `/Game/RA/UI/Rune/WBP_Rune_SocketSlot` | `URuneSocketSlotWdgt` | `SizeBox`(76×76) → `Overlay`: `SlotButton`(어두운 배경, 채움) · `VerticalBox`(HitTestInvisible: `Icon`·`NameText` 10) · `PermanentMark` "영구"(금색, 왼쪽 위) · `TemporaryMark` "임시"(하늘색) · `EmptyMark` "빈 소켓"(회색, 가운데) · `SelectedFrame`(노란 반투명, 기본 Collapsed) |
| `/Game/RA/UI/Backpack/WBP_Weapon_Sockets` | `UWeaponSocketWdgt` | `VerticalBox`: 머리줄(`Label_Weapon` "무기" · `WeaponNameValue` 16 · `GradeValue` 13) · `Label_Sockets` "룬 소켓 (영구 → 임시 → 빈 칸)" · `SocketContainer`(HorizontalBox). `SlotWidgetClass` = `WBP_Rune_SocketSlot`. `WBP_Backpack`의 `ContentBox` 퀵슬롯 줄 아래(`WeaponSockets`, 배치된 인스턴스에도 `SlotWidgetClass` 지정)에 둔다 |
| `/Game/RA/UI/Town/WBP_Town_EquipEntry` | `UTownEquipEntryWdgt` | `HorizontalBox`: `Overlay`(채움: `SelectButton` · `InfoRow`[HitTestInvisible: `Icon`·`NameText` 14·`GradeText` 12·`EquippedMark` "장착 중"(초록)] · `SelectedFrame`) · `EquipButton`["장착"]. `UnarmoredText` 기본값 |
| `/Game/RA/UI/Town/WBP_Town_Equip` | `UTownEquipWdgt` | `VerticalBox`: "장비"(18) · "무기 (선택하면 아래에서 영구 룬을 편집)" · `WeaponList` · "방어구" · `ArmorList` · "영구 소켓 — " `SelectedWeaponValue` · 안내 · `SocketContainer` · "보유 룬" · `EmptyRunesNotice` · `OwnedRuneList`(WrapBox). `EntryClass` = `WBP_Town_EquipEntry`, `SocketSlotClass` = `WBP_Rune_SocketSlot`. `WBP_Town_Screen`의 `MainVBox` 정산 대기 구역 아래(`TownEquip`, 배치된 인스턴스에도 `EntryClass`·`SocketSlotClass` 지정)에 둔다 |
| `/Game/RA/Equipment/DT_Equipment_Grade` | `UDataTable` (`FEquipmentGradeRow`) | 원본 `Content/RA/Data/Equipment/Grade.csv`. `UEquipmentDS::GradeTable`(`DefaultGame.ini` `[/Script/RA.EquipmentDS]`, 시작 무기 = 일반 망치 + `Rune:DA_Rune_Break`, 개발용 `bGrantTestEquipment` 시험 지급) |
| `/Game/RA/Armor/CT_Armor_Stat` | `UCurveTable` | 방어구 등급별 수치(보간 Constant, 열 1~5 = 등급). 원본 `Content/RA/Data/Armor/Stat.csv`(T025) |
| `/Game/RA/Armor/Leather/DA_Armor_Leather` · `GE_Armor_Leather_Stat` | `UArmorDefinitionDA` · `UGameplayEffect` | "가죽 갑옷". 등급 5개 모두 `GE_Armor_Leather_Stat`(Infinite, `MoveSpeed` MultiplyCompound = CT `Leather.MoveSpeedRatio`, `DodgeCooldownRate` × `Leather.DodgeCooldownRatio`, `MarkDetectRadius` × `Leather.DetectRadiusRatio`), 배낭 +2/+3/+4/+4/+4, 전설 안전 주머니 +1 |
| `/Game/RA/Armor/Plate/DA_Armor_Plate` · `GE_Armor_Plate_Stat` · `GE_Armor_Plate_FillHealth` | `UArmorDefinitionDA` · `UGameplayEffect` | "판금 갑옷". 등급 5개 모두 `GE_Armor_Plate_Stat`(Infinite, `MaxHealth` AddBase = CT `Plate.MaxHealthBonus`, `DamageReduction` AddBase = CT `Plate.DamageReduction`) + `GE_Armor_Plate_FillHealth`(Instant, `Healing` = CT `Plate.MaxHealthBonus`), 희귀·영웅·전설 `GrantedTags` = `State.StaggerResist` |
| `/Game/RA/Weapon/Spear/DA_Weapon_Spear` | `UWeaponDefinitionDA` | `DA_Weapon_Hammer` 복제. "Spear", 몽타주 없음(타별 애니메이션 `AS_Player_Spear_*`, 위 "창 공격 모션"), 피해 GE는 망치 것, 타별 피해 0.9/0.9/1.5(T039)·판정 길이 220/220/240·반지름 45/45/55·밀림 0.7/0.7/1.5, 3타 `DashDistance` 300·`DashDuration` 0.18, 3타 히트 스톱 0.05초·줌 8% |
| `/Game/RA/Test/015_WeaponSocket/*` | 테스트 015 | `Lvl_Test_WeaponSocket`(`Lvl_Test_RuneChoice` 복제: 입구 칸 성소 2개, GameMode Override = `GM_Test_WeaponSocket`), `GM_Test_WeaponSocket`(`GM_Test_RuneChoice` 복제, Pawn = `BP_Test_WeaponSocket_Player`, PC `PC_Player`), `BP_Test_WeaponSocket_Player`(`BP_PlayerChar` 자식, `EquipmentComp.bApplyTestLoadout` = true, `TestWeapon` = 일반 창 + 영구 파쇄 → 임시 소켓 1, `TestArmor` = 일반 가죽) |
| `/Game/RA/Item/Material/DA_Item_*` · `Item/Recipe/DA_Item_RecipeBook_*_Rare` | `UItemDefinitionDA` | 재료 3종(질긴 가죽 20/8G·강철 주괴 25/10G·룬 원석 35/14G, 구매/판매, MaxStack 10), 희귀 제작서 4종(망치·창·가죽·판금, 판매 60G, `UnlockRecipes` = 같은 이름 제작식). 수치 T029 |
| `/Game/RA/Recipe/DA_Recipe_*` | `URecipeDefinitionDA` | 14종: 망치·창·가죽·판금 일반/희귀, 영구 룬 6종(`DA_Recipe_Rune_<룬>`). 처음부터 해금 = 일반 망치·일반 가죽·일반 판금·룬 6종(룬은 `UnlockedRunes`로 막힘), 잠금 = 희귀 4종·일반 창(1번 의뢰). 골드·재료 T029 |
| `/Game/RA/Town/DA_Shop_Town` | `UShopDefinitionDA` | "거점 상점". 진열 = 회복 물약·질긴 가죽·강철 주괴(0) → 룬 원석·탐지 조명탄(누적 120G) → 긴급 귀환 부적(300G). 아이템·장비 매입 |
| `/Game/RA/Town/Facility/BP_TownFacilityAct_*` | `ATownFacilityAct` | `Storage`(창고 → `WBP_Town_Storage`), `Forge`(대장간 → `WBP_Town_Forge`), `Shop`(상점 → `WBP_Town_Shop`, `DA_Shop_Town`), `Depart`(출정 게시판 → `WBP_Town_Depart`). 레벨에 놓인 인스턴스에도 같은 값을 지정했다. 이름표 `NameplateWidget.WidgetClass` = `WBP_World_Label`(인스턴스에도) |
| `/Game/RA/Town/PC_Player_Town` | `ARAPC` (`PC_Player` 복제) | `bCombatInputEnabled` = false(훈련장 볼륨 안에서만 켜짐), `bMapInputEnabled` = true(M3-2, `MapWidgetClass` = `WBP_Town_Map`), `HUDWidgetClasses` = `WBP_Town_HUD`·`WBP_HUD_Tutorial`·`WBP_HUD_PlayerHealth`·`WBP_HUD_Radar`, `LookAction` = `IA_Look`, `QuickSlotBarClass` = `WBP_HUD_QuickSlotBar`·`bQuickSlotAlwaysEnabled`(12-03), `ReportWidgetClass` = `WBP_Town_Report`, `QuestCompleteWidgetClass` = `WBP_Town_QuestComplete`, `SystemMenuClass` = `WBP_System_Menu` |
| `/Game/RA/Town/GM_Town` · `Lvl_Town` | `ARAGM` · (레벨) | M2-3부터 `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player_Town`(이전 `PC_Town`·폰 없음). 레벨: 바닥 큐브 4000×4000(윗면 Z 0), `PlayerStart`(0, 0, 92), 시설 창고(800, −800)·대장간(800, 0)·상점(800, 800)·출정 게시판(−800, 0)(이름은 시설 이름표) |
| `/Game/RA/UI/Town/WBP_Town_HUD` · `Storage` · `Depart` · `Shop` · `Forge` | `UTownHUDWdgt` · 시설 화면 | 시설 화면 공통 틀: `Backdrop`(반투명) → `PanelSize`(960×680) → `Panel` → `Content`(머리줄 `TitleText`·`CloseButton`). 창고: 탭 버튼 5개 + `TabSwitcher`(각 탭 ScrollBox 안에 `WBP_Town_EquipWeapon`·`WBP_Town_EquipArmor`·`WBP_Town_StorageRune`·`WBP_Town_ItemGrid`(보기)·`WBP_Town_StoredMapList`). 출정: `DepartList`·`PendingNotice`·보관 지도 목록·준비 칸 수·`LoadoutGrid`(준비 칸, 빼기)·`ConsumableGrid`(창고 소비템, 챙기기). 상점: 골드·누적 거래·다음 해금, 구매/판매 탭, `BuyList`, `EquipmentSellList`, `ItemSellGrid`(판매). 대장간: 골드·`RecipeList`. HUD: 왼쪽 위 골드(레이더 오른쪽, 여백 220·24), 가운데 정산 대기(`PendingSection`), 아래 조작 안내. 배치한 자식 위젯의 클래스 값은 인스턴스에 지정했다 |
| `/Game/RA/UI/Town/WBP_Town_ItemEntry` · `ItemGrid` · `StoredMapList` · `StorageRune` · `EquipWeapon` · `EquipArmor` · `ShopEntry` · `SellEntry` · `RecipeEntry` | 각 위젯 클래스 | 줄 위젯과 목록. 엔트리 줄(아이템·상점·판매·제작식·장착·보관 지도·출정)은 모두 `EntryRoot`(VerticalBox) → 위쪽 구분선 `Divider`(Image 1px) + 카드 `EntryCard`(Border, 어두운 배경·여백 10/6) 안에 내용(2026-11-30 사용자 요청). `WBP_Town_EquipWeapon` = `WBP_Town_Equip` 복제에서 방어구 목록을 뺀 것, `WBP_Town_EquipArmor` = 방어구 목록만. `WBP_Town_RecipeEntry.ReasonTexts`에 막힌 이유 문구, 이름 줄 끝 `OwnedText`(보유 수) |
| `/Game/RA/Test/016_TownEconomy/*` | 테스트 016 | `Lvl_Test_TownEconomy`(`Lvl_Town` 복제, GameMode Override = `GM_Test_TownEconomy`), `GM_Test_TownEconomy`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 시험 재료는 `DefaultGame.ini` `[/Script/RA.TownDS]` `TestTownItems` |
| `/Game/RA/Rune/DT_Rune_Unlock` | `UDataTable` (`FRuneUnlockRow`) | 원본 `Content/RA/Data/Rune/Unlock.csv`(T032): 파쇄 0(시작 해금), 수호·불꽃·돌풍 0.35, 벼락 0.25, 흡혈 0.25(T039, 처음 0.2). `UTownDS::RuneUnlockTable` |
| `/Game/RA/UI/HUD/WBP_HUD_DeathNotice` | `UUserWidget` | 쓰러짐 안내: `Backdrop`(검정 0.6, 가운데) → `NoticeBox`("쓰러졌습니다" 34 · 구출 안내 16 · 잃는 것 안내 12). `PC_Player.DeathNoticeClass` |
| `/Game/RA/UI/Town/WBP_Town_Report` | `UExpeditionReportWdgt` | 정산 결과창: `Backdrop` → `PanelSize`(760×620) → `Panel` → `Content`[`SurvivedPanel`("무사 귀환"·안내) · `RescuedPanel`("구출되었습니다"·안내) · `BodyScroll` → `Body`(창고에 넣은 아이템 `RecoveredEmptyNotice`·`RecoveredList` · `RecipeUnlockText` · `RuneSection`[`RuneProgressText`] · `LostSection`[`LostList`] · `MapLostNotice` · `EquipmentLossSection`[`EquipmentLossText`] · `NoEquipmentLostNotice` · `RescueWeaponNotice`) · `CloseButton`("확인 (Esc)")]. `ItemEntryClass` = `WBP_Town_ItemEntry`. `PC_Player_Town.ReportWidgetClass` |
| `/Game/RA/Test/017_Settlement/*` | 테스트 017 | `Lvl_Test_Settlement`(`Lvl_Town` 복제, GameMode Override = `GM_Test_Settlement`), `GM_Test_Settlement`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정 → 귀환·사망 → `Lvl_Town`(TownLevel)에서 결과창 |
| `/Game/RA/Enemy/GiantSpider/BP_EnemyGiantSpiderChar` | `AEnemyChar` (`BP_EnemyMineSpiderChar` 복제) | 광산 거대 거미(보스, T035). `bIsBoss`, `DisplayName` "광산 거대 거미", `EnemyData` = `DT_Dungeon_OldMine_EnemyData` `GiantSpider`(HP 450(12-02 너프, T035 600)·ATK 18·피감 0.1·SPD 320·감지 1600/2400·사거리 780(T039)·경직/역경직/밀림 0), `DefaultOwnedTags` = `Team.Enemy`·`State.StaggerResist`, `BT_Enemy_Chase`, 시야 불필요, `DropTable` = `DT_Enemy_GiantSpider_Drop`(← `Data/Enemy/GiantSpiderDrop.csv`: 독니 100%, 희귀 제작서 4종 각 35%), 메시 배율 1.8/1.8/1.35·캡슐 70/120·`MI_Enemy_GiantSpider`(적갈색). `StartupAbilities` = 아래 GA 4종. `DA_Dungeon_OldMine.Floors[2].BossClass` |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_Summon` | `UEnemySummonGA` | 체력 50% 이하(`PatternMaxHealthRatio` 0.5)·비중 4·거리 제한 없음·준비 0.9·회복 1.0·쿨 16(T039), `BP_EnemyMineSpiderChar` 2 : `BP_EnemyWebSpiderChar` 1, 2마리씩·동시 3·반경 350·드롭 없음, 모션 `MM_Attack_01`(지연 0.4) |
| `/Game/RA/Enemy/GiantSpider/GA_Enemy_GiantSpider_*` | `UEnemyMeleeGA` · `UEnemyChargeGA` · `UEnemyHazardGA` | 모두 `bApplyEnemyDataAttack` = false. 근접(`GA_Enemy_OreBeetle_Melee` 복제): 배율 1.0·준비 0.55·회복 0.75·쿨 2·비중 3·거리 0~300·판정 60/200/100. 돌진(`GA_Enemy_MineWorm_Charge` 복제): 1.35·0.85·1.15·4·비중 2·260~780·850cm/0.5초·지나침 180. 거미집: 0·0.75·0.85·8·비중 1.5·180~780·장판 3개·흩어짐 280·최대 거리 850·동시 6·감속 GE 0.75초 |
| `/Game/RA/Enemy/GiantSpider/BP_Enemy_GiantSpider_Web` | `AEnemyHazardAct` | 반지름 180·수명 8.5(T039)·주기 0.5, 메시 엔진 Plane(Z +3) + `MI_Enemy_WebSpider_Web` |
| `/Game/RA/Quest/DA_Quest_OldMine_Survey` · `DA_Quest_OldMine_Boss` | `UQuestDefinitionDA` | 1-1 "옛 광산 · 갱도 조사"(`RequiredMarks` = `BoundaryStone`, `RewardItems` = `DA_Item_RecipeBook_Spear_Common` ×1, 완료금 0, SortOrder 1) → 1-2 "옛 광산 · 거대 거미 토벌"(선행 = Survey, `RequiredKills` = `BP_EnemyGiantSpiderChar`, `RewardGold` 200, 완료 화면 "옛 광산 의뢰 완료 (MVP)", SortOrder 2). 둘 다 `Dungeon` = `DA_Dungeon_OldMine` |
| `/Game/RA/Item/Recipe/DA_Item_RecipeBook_Spear_Common` · `Item/Byproduct/DA_Item_GiantSpiderFang` | `UItemDefinitionDA` | 일반 창 제작서(판매 30G, `UnlockRecipes` = `DA_Recipe_Spear_Common`), 거대 거미 독니(부산물, 판매 80G, 최대 5). 희귀 제작서 4종 `BuyPrice` 0으로 되돌림, `DA_Shop_Town` 임시 진열 4줄 제거(M3-1) |
| `/Game/RA/UI/Town/WBP_Town_QuestBoard` · `WBP_Town_QuestEntry` | `UTownQuestBoardWdgt` · `UTownQuestEntryWdgt` | 게시판: `BoardRoot` → `QuestList`·`EmptyNotice`, `EntryClass` = 의뢰 한 줄. `WBP_Town_Depart` `DepartBody` 맨 위에 "길드 의뢰" 라벨 + `QuestBoard`(인스턴스에도 `EntryClass`). 한 줄: 엔트리 공통 틀(`EntryRoot` → `Divider` + `EntryCard`) → 이름·완료/진행 중 표시·설명·"완료 조건" `ConditionText`·"보상" `RewardText` |
| `/Game/RA/UI/Map/WBP_Dungeon_QuestTracker` · `UI/HUD/WBP_HUD_BossBar` | `UQuestTrackerWdgt` · `UBossHealthBarWdgt` | 진행: `TrackerRoot`(어두운 Border, 여백 10/6) → `TrackerText`(13, 줄바꿈). `WBP_Dungeon_Map` `LeftVBox`의 `MapInfo` 바로 아래 `QuestTracker`(Tab을 누를 때만 보인다). 보스 바: `RootCanvas` → `BarRoot`(위 가운데, Y 24) → `BossNameText`(20 금색) + `BarSize`(640×20) → `HealthBar`(빨강) + `HealthText`. `PC_Player.HUDWidgetClasses` = 보스 바만 |
| `/Game/RA/UI/Town/WBP_Town_QuestComplete` | `UQuestCompleteWdgt` | `Backdrop` → `PanelSize`(폭 680) → `Panel` → `TitleText`(30 금색)·`QuestNameText`·`MessageText`·`CloseButton`("확인 (Esc)"). `PC_Player_Town.QuestCompleteWidgetClass`. `WBP_Town_Report` `Body` 맨 위에 `QuestSection`("길드 의뢰" · `QuestText` · `QuestRewardList`) |
| `/Game/RA/Test/018_BossQuest/*` | 테스트 018 | `Lvl_Test_BossQuest`(`Lvl_Town` 복제, GameMode Override = `GM_Test_BossQuest`), `GM_Test_BossQuest`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정 → `Lvl_OldMine` → 귀환 → `Lvl_Town`(TownLevel) |
| `/Game/RA/Feedback/CS_Impact_Light` · `CS_Impact_Heavy` · `CS_Boss_Roar` | `UDefaultCameraShakeBase` | Perlin 패턴(T038): Light 0.18초·위치 Y5/Z4cm, Heavy 0.24초·Y10/Z9, Boss Roar 0.85초·Y12/Z14, 회전 Yaw 0 |
| `/Game/RA/Feedback/NS_Feedback_HitSpark` · `ImpactBurst` · `Explosion` | `UNiagaraSystem` | 임시 이펙트(Niagara 템플릿 `DirectionalBurst`·`RadialBurst`·`SimpleExplosion` 복제). 소리는 넣지 않았다(엔진에 게임용 사운드 에셋 없음) |
| 피드백 칸 연결 (M3-2) | 각 BP·DA | 망치·창 모든 타 `HitFeedback` = HitSpark(0.6), 3타 `ImpactFeedback` = Heavy(망치 1.0, 창 0.7) + ImpactBurst. `BP_PlayerChar.HitReactComp.ReactFeedback` = Light. 충격파 Heavy 0.85/1200cm + ImpactBurst, 화염 폭발 0.8/1400 + Explosion, 방어막 폭발 0.75/1000 + ImpactBurst(`StartFeedback`). 보스 돌진 `AttackFeedback` Heavy 0.85/1600. 적 6종 `DeathFeedback` = ImpactBurst(0.7). 금 간 벽 `BreakFeedback` = Explosion(0.8) |
| `/Game/RA/Enemy/GiantSpider/LS_Boss_GiantSpider_Phase2` | `ULevelSequence` | 30fps, 0~54프레임(1.8초). 스폰 Cine Camera(원점 = 칸 가운데, +X = 보스 정면) 위치 (700,0,300) → (430,0,150) → (400,0,150) → (700,0,380), 피치 −18 → −4 → 2 → −28, Yaw 180, Camera Cut 0~54. 보스 바인딩은 없다(포효 모션은 코드의 `RoarAnimation`) |
| `BP_EnemyGiantSpiderChar.HealthCinematics[0]` | `FEnemyHealthCinematic` | 0.5, 위 시퀀스, 도약 0.65초·340cm, 착지 `CS_Boss_Roar` 0.65 + Explosion 1.2, 포효 `MM_Attack_01`(0.7배속, 임시)·0.25초 뒤 `CS_Boss_Roar` 1.0 + ImpactBurst 1.5, 시퀀스 없을 때 1.8초 |
| `/Game/RA/Tutorial/DA_Tutorial_Training` | `UTutorialDefinitionDA` | 7단계(T038): 이동 → 기본 공격 ×2(`Event.Rune.BasicHit`) → 3타 피니시 → 회피 → 조사(거점 시설 E) → Tab → 퀵슬롯(회복 물약 1개 지급). 끝 문구 |
| `/Game/RA/UI/HUD/WBP_HUD_Tutorial` | `UTutorialWdgt` | `RootCanvas` → `TutorialRoot`(왼쪽, Y 22%, 어두운 Border) → `TutorialBox`(380) → `StepCounterText`·`StepTitleText`(22 금색)·`StepDescriptionText`(15 줄바꿈)·`ProgressText`·`SkipButton` / `CompletedPanel`(위 가운데, 기본 Collapsed) → `CompletedText`. `PC_Player_Town.HUDWidgetClasses` |
| `/Game/RA/UI/System/WBP_System_Menu` | `USystemMenuWdgt` | `Backdrop`(검정 0.6, 가운데) → `MenuRow`: `MenuPanel`(300: "일시 정지" · `ResumeButton` · `OptionsButton` · `OptionsPanel`[`OptionsVBox`: `OptionsRow`(`CameraShakeCheck` "카메라 흔들림 사용") · `SensitivityRow`("마우스 감도" · `MouseSensitivitySlider`(130) · `MouseSensitivityValue`), 기본 Collapsed] · `SkipTutorialButton` · `QuitButton` · `QuitConfirmPanel`[확인 문구 · `QuitConfirmButton` · `QuitCancelButton`, 기본 Collapsed] · `ExpeditionQuitWarning`) · `ControlsPanel`("조작 안내" + 키 8줄, T038 문구). `PC_Player`·`PC_Player_Town.SystemMenuClass` |
| `/Game/RA/UI/Town/WBP_Town_Map` · `WBP_Town_MapGrid` | `UUserWidget` · `UTownMapGridWdgt` | 거점 Tab 화면: `Backdrop`(검정 0.55, 가운데) → `MapRow`: "거점 지도" + `MapBox`(560×560) → `MapGrid` / `Spacer(24)` / `BackpackBox`(320) → `Backpack`(`WBP_Backpack`, 인스턴스 `SlotWidgetClass` 지정). 루트·자신 `SelfHitTestInvisible` |
| `/Game/RA/Town/Training/BP_Town_TrainingDummy` · `DT_Town_TrainingDummy_Stats` | `ATrainingDummyChar` · `UDataTable` | `BP_Test_RuneEffects_Dummy` 복제 후 부모를 `ATrainingDummyChar`로 바꿈(체력 2000, `Team.Enemy`, 이동 0, 회복 0.5초·100%). 통계 테이블은 테스트 것 복제(CSV 원본 없음) |
| `/Game/RA/Town/Lvl_Town` (M3-2 추가) | (레벨) | `TrainingZoneVol_0`(-1000, -1300, 300, `ZoneBox` 800×600×300 반경 → X −1800~−200, Y −1900~−700), `TutorialDefinition` = `DA_Tutorial_Training`, 시작 지점 `TargetPoint_0`(-1000, -950, 92, Yaw −90), 허수아비 2개(-1200, -1550)·(-800, -1600). 훈련장 구역 표시(바닥·이름표)는 없다 |
| `/Game/RA/Test/019_TrainingFeedback/*` | 테스트 019 | `Lvl_Test_TrainingFeedback`(`Lvl_Town` 복제, 훈련장 포함, GameMode Override = `GM_Test_TrainingFeedback`), `GM_Test_TrainingFeedback`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). PIE는 저장을 쓰지 않아(`bUseSaveInEditor` false) 매번 새 게임 → 튜토리얼이 시작된다 |
| `/Game/RA/Test/020_Extensibility/*` | 테스트 020 | 확장성 테스트(M3-3): `DA_Dungeon_Dummy`·`DT_Dungeon_Dummy_GridPreset`·`DT_Dungeon_Dummy_Enemy`·`DA_Weapon_Dummy`(위 "확장성 테스트와 패키징"), `Lvl_Test_Extensibility`(`Lvl_OldMine` 복제: 그리드 액터 `Dungeon` = 더미 던전, MapSeed 무작위, GameMode Override = `GM_Test_Extensibility`), `GM_Test_Extensibility`(`GM_Default` 복제, Pawn = `BP_Test_Extensibility_Player`, PC `PC_Player`), `BP_Test_Extensibility_Player`(`BP_Test_WeaponSocket_Player` 복제: `bApplyTestLoadout`, 희귀 더미 대검 + 영구 파쇄·돌풍, 일반 판금). 패키지에는 들어가지 않는다 |
| `/Game/RA/UI/HUD/WBP_HUD_PlayerHealth` · `WBP_Enemy_HealthBar` · `WBP_HUD_DamageNumber` | `UCombatHealthBarWdgt` · `UDamageNumberWdgt` | 플레이어: `RootCanvas` → `HealthRoot`(왼쪽 아래, 여백 24) → `HealthText`(16 굵게) · `HealthBarSize`(320×20) → `HealthBar`(빨강) · `ShieldBarSize`(320×8) → `ShieldBar`(하늘색), `bFollowOwningPawn`. 적: `BarRoot` → `NameText`(11, 외곽선 1, 가운데, 2026-12-12) · 90×8 `HealthBar` · 90×4 `ShieldBar`, `bHideWhenDead`, 체력 문구 없음. 피해 숫자: `DamageText`(26 굵게, 노랑, 외곽선 2). `PC_Player`·`PC_Player_Town`의 `DamageNumberClass`, 광산 적 5종 `HealthBarWidgetClass` |
| `/Game/RA/Dungeon/CrackedWall/NS_CrackedWall_Dust` | `UNiagaraSystem` | `FountainLightweight` 템플릿 복제(임시). `BP_CrackedWallAct.AmbientEffect`(Z 30, 배율 0.5) |
| `/Game/RA/Test/021_PlaytestFeedback/*` | 테스트 021 | 플레이 테스트 피드백 6건(위 결정): `Lvl_Test_PlaytestFeedback`(`Lvl_Town` 복제, GameMode Override = `GM_Test_PlaytestFeedback`), `GM_Test_PlaytestFeedback`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 본편 `Lvl_OldMine`, 귀환하면 `Lvl_Town` |
| `/Game/RA/Player/Input/IA_Look` | `UInputAction` | `IA_Move` 복제(Axis2D). `IMC_Player` Mouse XY(수정자 없음), `PC_Player`·`PC_Player_Town.LookAction` (3인칭, 2026-12-03) |
| `/Game/RA/UI/HUD/WBP_HUD_Radar` · `WBP_HUD_RadarView` | `UUserWidget` · `URadarWdgt` | `RootCanvas`(SelfHitTestInvisible) → `RadarBox`(SizeBox 180×180, 앵커 왼쪽 위, 여백 24) → `Radar`(`WBP_HUD_RadarView`, 위젯 트리 없음, C++ NativePaint). `PC_Player`·`PC_Player_Town`의 `HUDWidgetClasses` |
| `/Game/RA/Test/022_ThirdPersonRadar/*` | 테스트 022 | 3인칭·레이더: `Lvl_Test_ThirdPersonRadar`(`Lvl_Test_MineEnemies` 복제: 평지 + 방 5개에 광산 적 5종, GameMode Override = `GM_Test_ThirdPersonRadar`), `GM_Test_ThirdPersonRadar`(`GM_Test_MineEnemies` 복제: `BP_PlayerChar`·`PC_Player`) |
| `/Game/RA/Test/023_DetectPotionFlare/*` | 테스트 023 | 탐지 반경·물약 등급·조명탄 빛: `Lvl_Test_DetectPotionFlare`(`Lvl_OldMine` 복제, MapSeed 무작위, GameMode Override = `GM_Test_DetectPotionFlare`), `GM_Test_DetectPotionFlare`(`GM_Test_Extensibility` 복제, Pawn = `BP_Test_DetectPotionFlare_Player`, PC `PC_Player`), `BP_Test_DetectPotionFlare_Player`(`BP_Test_WeaponSocket_Player` 복제: 일반 망치 + 파쇄, 전설 가죽, 시작 아이템 하급 3·중급 2·상급 1·조명탄 1) |
| `/Game/RA/Player/BP_Player_AttackRange` · `MI_Player_AttackRange` | `BP_EnemyTelegraphAct` 복제 · `M_Enemy_Telegraph` 인스턴스 | 무기 공격 범위 표시(M3-4). `ShapeMesh` 머티리얼 = MI(Color 0.2/0.7/1, Opacity 0.25). `GA_Player_HammerCombo.AttackRangeClass` |
| `/Game/RA/Test/026_PlaytestFixes/*` | 테스트 026 | 플레이 테스트 피드백 2(위 결정): `Lvl_Test_PlaytestFixes`(`Lvl_Town` 복제, GameMode Override = `GM_Test_PlaytestFixes`), `GM_Test_PlaytestFixes`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 본편 `Lvl_OldMine`, 귀환하면 `Lvl_Town`. 창고 화면 = 탭 5개 중 [아이템](보관함 + 오른쪽 `InventoryGrid`), 출정 화면 = 인벤토리 보기만, 결과창 `KeptSection` |
| `/Game/RA/Test/028_ExternalAssets/*` | 테스트 028 | 외부 에셋 적용(위 결정): `Lvl_Test_ExternalAssets`(`Lvl_Test_MineEnemies` 복제, 적 5종을 새 BP로 다시 배치 + 거대 거미 (−2500, 0), GameMode Override = `GM_Test_ExternalAssets`), `GM_Test_ExternalAssets`(`GM_Test_MineEnemies` 복제: `BP_PlayerChar`·`PC_Player`). 레벨에 놓인 적 인스턴스는 예전 값을 가질 수 있어 외부 에셋 2는 테스트 029로 본다 |
| `/Game/RA/Test/029_DungeonDressing/*` | 테스트 029 | 외부 에셋 적용 2(위 결정): `Lvl_Test_DungeonDressing`(`Lvl_OldMine` 복제, 출정 없이 Play하면 무작위 MapSeed의 옛 광산, GameMode Override = `GM_Test_DungeonDressing`), `GM_Test_DungeonDressing`(`GM_Test_WeaponSocket` 복제: Pawn = `BP_Test_WeaponSocket_Player`(일반 창 + 영구 파쇄, 재사용), PC `PC_Player`) |
| `/Game/RA/Test/030_SpearMotion/*` | 테스트 030 | 창 공격 모션(위 결정): `Lvl_Test_SpearMotion`(`Lvl_Test_DungeonDressing` 복제, 무작위 MapSeed의 옛 광산, GameMode Override = `GM_Test_SpearMotion`), `GM_Test_SpearMotion`(`GM_Test_DungeonDressing` 복제: Pawn = `BP_Test_WeaponSocket_Player`(일반 창 + 영구 파쇄, 재사용), PC `PC_Player`) |
| `/Game/RA/Test/031_EnemyNameplate/*` | 테스트 031 | 적 체력 바 위 이름(2026-12-12 사용자 요청): `Lvl_Test_EnemyNameplate`(`Lvl_Test_ExternalAssets` 복제: 평지 방 5개 광산 적 5종 + 거대 거미, GameMode Override = `GM_Test_EnemyNameplate`), `GM_Test_EnemyNameplate`(`GM_Test_ExternalAssets` 복제: `BP_PlayerChar`·`PC_Player`) |
| `/Game/RA/Test/033_AttackMotion/*` | 테스트 033 | 망치 공격 모션·적 이름·적 다시 배치(위 결정): `Lvl_Test_AttackMotion`(`Lvl_Test_MeshFollow` 복제: 평지 방 5개 광산 적 5종 + 거대 거미, GameMode Override = `GM_Test_AttackMotion`), `GM_Test_AttackMotion`(`GM_Test_MeshFollow` 복제: `BP_PlayerChar`·`PC_Player`) |
| `/Game/RA/Test/034_TownDressing/*` | 테스트 034 | 거점 꾸미기(위 결정): `Lvl_Test_TownDressing`(꾸민 `Lvl_Town` 복제, GameMode Override = `GM_Test_TownDressing`), `GM_Test_TownDressing`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 `Lvl_OldMine`, 귀환하면 `Lvl_Town` |
| `/Game/RA/Test/035_DungeonMarkers/*` | 테스트 035 | 성소·표식·계단·귀환 모습(위 결정): `Lvl_Test_DungeonMarkers`(`Lvl_Test_DungeonDressing` 복제, 무작위 MapSeed의 옛 광산, GameMode Override = `GM_Test_DungeonMarkers`), `GM_Test_DungeonMarkers`(`GM_Test_DungeonDressing` 복제: `BP_Test_WeaponSocket_Player`·`PC_Player`) |
| `/Game/RA/Test/036_PoolLoading/*` | 테스트 036 | 오브젝트 풀링·로딩 화면(위 결정): `Lvl_Test_PoolLoading`(`Lvl_Town` 복제, GameMode Override = `GM_Test_PoolLoading`), `GM_Test_PoolLoading`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 `Lvl_OldMine`, 귀환하면 `Lvl_Town`. 옛 광산 웜업 = `DA_Dungeon_OldMine.PoolWarmup`(모듈 16·문 24·금 간 벽 6·계단 2·귀환 2·표식 6·성소 3·광산 적 5종 4씩·거대 거미 1) |
| `/Game/RA/Town/MI_Town_TrainingGround` | `M_Dungeon_WorldTiled` 인스턴스 | `MI_Dungeon_Wall` 복제, `Tint` (1.35, 1.1, 0.75), `TileSize` 350. 거점 훈련장 바닥판 |
| `/Game/RA/Town/MI_Town_AnvilMetal` | `M_Dungeon_WorldTiled` 인스턴스 | `MI_Dungeon_Wall` 복제, `Tint` (0.16, 0.16, 0.18), `TileSize` 80, `Roughness` 0.3. 대장간 모루 |
| `/Game/RA/Test/032_MeshFollow/*` | 테스트 032 | 겉모습 메시·적 뼈 고정(위 결정): `Lvl_Test_MeshFollow`(`Lvl_Test_EnemyNameplate` 복제: 평지 방 5개 광산 적 5종 + 거대 거미, GameMode Override = `GM_Test_MeshFollow`), `GM_Test_MeshFollow`(`GM_Test_EnemyNameplate` 복제: `BP_PlayerChar`·`PC_Player`) |
| `/Game/RA/Dungeon/Module/BP_DungeonModuleAct_OldMine` · `M_Dungeon_WorldTiled` · `MI_Dungeon_Floor` · `MI_Dungeon_Wall` | `ADungeonModuleAct` · 머티리얼 | 옛 광산 칸 모듈(위 "외부 에셋 적용 2"). `DA_Dungeon_OldMine.Modules` 네 역할 |
| `/Game/RA/Test/027_TownInventorySync/*` | 테스트 027 | 거점 인벤토리 = 탐사 배낭(위 결정): `Lvl_Test_TownInventorySync`(`Lvl_Town` 복제, GameMode Override = `GM_Test_TownInventorySync`), `GM_Test_TownInventorySync`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 `Lvl_OldMine`, 귀환하면 `Lvl_Town` |
| `/Game/RA/UI/Town/WBP_Town_StorageSlots` | `UTownStorageSlotsWdgt` | `Root`(VerticalBox): `CategoryTabContainer`(WrapBox) · `SlotScroll` → `SlotContainer`(WrapBox) · `EmptyNotice` · `SelectedPanel`(Border, 기본 Collapsed) → `SelectedNameText`(16)·`SelectedDescriptionText`(12 줄바꿈)·`SelectedInfoText`(11)·`MoveToInventoryButton`["인벤토리로"]. `SlotWidgetClass` = `WBP_Inventory_Slot`. `WBP_Town_Storage` 아이템 탭 `ItemRow` = `StorageSlots` + 오른쪽 `InventoryBoxSize`(330) → `InventoryBackpack`(`WBP_Backpack`), `WBP_Town_Depart` `LoadoutBackpack`(`WBP_Backpack`, 320). 인스턴스에도 `SlotWidgetClass` |
| `/Game/RA/Player/Input/IA_SkipTutorial` | `UInputAction` | `IA_Interact` 복제. `IMC_Player` T, `PC_Player`·`PC_Player_Town.SkipTutorialAction`. `PC_Player_Town.bSyncTownInventory` = true |
| `/Game/RA/Test/024_SealCells/*` | 테스트 024 | 미개방 칸 봉쇄·벽 높이·정산 커서·구분선: `Lvl_Test_SealCells`(`Lvl_Town` 복제, GameMode Override = `GM_Test_SealCells`), `GM_Test_SealCells`(`GM_Town` 복제: `BP_PlayerChar`·`PC_Player_Town`). 출정하면 본편 `Lvl_OldMine`, 귀환하면 `Lvl_Town` |
| `/Game/RA/Rune/DA_RuneChoicePool_OldMine` | `URuneChoicePoolDA` | `Entries` = 룬 6종(`DA_Rune_Break` 비중 0.5, `DA_Rune_Guard`·`DA_Rune_Fire`·`DA_Rune_Gust`·`DA_Rune_Lightning`·`DA_Rune_Vampire` 각 1.0), `ChoiceCount` 3, `bExcludeMaxStacked` true |
| `/Game/RA/Rune/Shrine/BP_RuneShrineAct` | `ARuneShrineAct` | 기본 모습(엔진 원뿔 — 표식 원기둥과 구분, 조사 반경 250). `DT_Dungeon_OldMine_Discovery` `RuneShrine` 행의 `ActorClass` |
| `/Game/RA/Test/010_RuneChoice/GM_Test_RuneChoice` | `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `/Game/RA/Test/010_RuneChoice/Lvl_Test_RuneChoice` | (레벨) | `Lvl_Test_DungeonGrid` 복제. GameMode Override = `GM_Test_RuneChoice`. 입구 칸(원점)에 `BP_RuneShrineAct` 2개 직접 배치(`(300, -250, 100)`, `(300, 250, 100)`) |
| `/Game/RA/Enemy/AI/BB_Enemy` | `UBlackboardData` | 키 `SelfActor`(엔진 기본)·`TargetActor`(Object, Actor)·`TargetDistance`(Float)·`InAttackRange`(Bool)·`CanAct`(Bool)·`IsAttacking`(Bool)·`MoveLocation`(Vector)·`TooClose`(Bool, 서비스가 적의 `RetreatDistance`로 계산). 에디터에서 손으로 생성(MCP 미지원) |
| `/Game/RA/Enemy/AI/BT_Enemy_Chase` | `UBehaviorTree` | `BB_Enemy`. Root → Selector(서비스 `UEnemyTargetBTS`) → [Selector(데코 `CanAct` Is Set·Both, `TargetActor` Is Set·Both) → [Sequence(데코 `InAttackRange` Is Set·Lower Priority) → `UEnemyAttackBTT`(`Ability.EnemyAttack`) → Wait 0.2] / MoveTo `TargetActor`(반경 50)] / Wait 0.2. 벌레·딱정벌레·박쥐용. 세 BT 공통: `CanAct`·`TargetActor`는 Both(기절·목표 상실 시 하던 일을 끊음), 공격 가지 조건은 Lower Priority(이동은 끊고 들어오지만, 준비·돌진 중 사거리를 벗어나도 공격은 끊지 않음) |
| `/Game/RA/Enemy/AI/BT_Enemy_Orbit` | `UBehaviorTree` | Chase와 같은 틀. 행동 Selector → [Sequence(데코 `InAttackRange` Is Set·Lower Priority) → `UEnemyAttackBTT`] / [Sequence → `UEnemyRepositionBTT`(Orbit, 반경·각도는 적의 `OrbitDistance`·`OrbitAngleStep`, 방향 번갈아, 결과 `MoveLocation`) → MoveTo `MoveLocation`(반경 50) → Wait 0.3]. 둘레 반경을 사거리(거미 250) 안에 두어 쿨다운 동안 돌고, 쿨다운이 끝나면 공격 가지가 이긴다. 광산 거미용 공격 노드는 `bWaitUntilReady` = false(쿨다운 동안 기다리지 않고 둘레를 돈다). |
| `/Game/RA/Enemy/AI/BT_Enemy_Ranged` | `UBehaviorTree` | Chase와 같은 틀. 행동 Selector → [Sequence(데코 `TooClose` Is Set·Lower Priority) → `UEnemyRepositionBTT`(KeepDistance, 거리는 적의 `KeepDistance`, 결과 `MoveLocation`) → MoveTo `MoveLocation`(반경 50)] / [Sequence(데코 `InAttackRange` Is Set·Lower Priority) → `UEnemyAttackBTT` → Wait 0.5] / MoveTo `TargetActor`(반경 50). 거미줄 거미용. 거리 수치는 BT가 아니라 적 BP(`Enemy|AI|Positioning`) × 던전 `EnemyPositioningScale`(2026-11-26 사용자 결정: 적마다·던전 난이도마다 다르게). 거미줄 거미는 `RetreatDistance` 0(BT 물러나기 끔, 공격 GA의 한 번 뒷걸음만 씀) |
| `/Game/RA/Test/011_HitReaction/DT_Test_HitReaction_EnemyStats` | `UDataTable` (`AttributeMetaData`) | 원본 `Content/RA/Data/Test/HitReactionEnemyStats.csv`. `MaxHealth`·`Health` 300, `AttackPower` 10, `MoveSpeed` 250 |
| `/Game/RA/Test/011_HitReaction/GA_Test_HitReaction_Melee` | `UEnemyMeleeGA` | `DamageEffect` = `GE_Combat_Damage`, `DamageMultiplier` 1, `WindupTime` 0.5, `RecoveryTime` 0.6, `Cooldown` 1.0, `HitRange` 120, `HitRadius` 60, `bDrawDebugHit` true |
| `/Game/RA/Test/011_HitReaction/BP_Test_HitReaction_Enemy` | `AEnemyChar` | 메시 `SKM_Manny_Simple` + `ABP_Unarmed`, `InitStatsTable` = `DT_Test_HitReaction_EnemyStats`, `DefaultOwnedTags` = `Team.Enemy`, `StartupAbilities` = `GA_Test_HitReaction_Melee`, `AttackRange` 150, `HitReactComp`(경직 0.4초, `CancelAbilityTags` = `Ability.EnemyAttack`, 밀림 40/0.15초(사용자 조정, 무기 타별 배율이 곱해진다), 히트 스톱·무적 0), `BehaviorTree` = `BT_Enemy_Chase` |
| `/Game/RA/Test/011_HitReaction/GM_Test_HitReaction` | `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `/Game/RA/Test/011_HitReaction/Lvl_Test_HitReaction` | (레벨) | `Lvl_Test_DungeonGrid` 복제. GameMode Override = `GM_Test_HitReaction`, `NavMeshBoundsVolume`(중심 (2400, 2400, 0), 크기 8000×8000×1000). 입구 칸에 `BP_Test_HitReaction_Enemy` 2마리(`(350, -80, 92)`·`(350, 80, 92)`)와 진영 없는 `BP_Test_PlayerMoveCombo_Dummy` 1개(`(350, 320, 92)`) 배치 |
| `/Game/RA/Enemy/CT_Enemy_Stat` | `UCurveTable` | 적 GE 수치(보간 Constant, 열 1). `OreBeetle.ShellReduction` 0.5, `WebSpider.SlowRatio` 0.6, `MineBat.HitHeal` 1. 원본 CSV는 `Content/RA/Data/Enemy/Stat.csv` |
| `/Game/RA/Enemy/MineWorm/BP_EnemyMineWormChar` | `AEnemyChar` | 광산 슬라임(2026-12-12 이전 이름 광산 벌레). `SKM_Manny_Simple` + `ABP_Unarmed` + `MI_Enemy_MineWorm`(주황갈색, 스케일 0.9×0.9×0.75), `Team.Enemy`, `DT_Enemy_MineWorm_Stats`(HP 60·ATK 11·SPD 280), `DT_Enemy_MineWorm_Drop`(`Item:BugCarapace` 0.8), `BT_Enemy_Chase`, `AttackRange` 500, `GA_Enemy_MineWorm_Charge`(`UEnemyChargeGA`: 준비 0.6·돌진 600/0.4·회복 0.8·쿨 1.5), `HitReactComp`(경직 0.4·밀림 40/0.15) |
| `/Game/RA/Enemy/OreBeetle/BP_EnemyOreBeetleChar` | `AEnemyChar` | 철갑 개미(이전 이름 광석 딱정벌레). `MI_Enemy_OreBeetle`(청회색, 스케일 1.2×1.2×1.05), `Team.Enemy`, `DT_Enemy_OreBeetle_Stats`(HP 60·ATK 12·SPD 180), `DT_Enemy_OreBeetle_Drop`(`Item:OreShell` 0.85), `BT_Enemy_Chase`, `AttackRange` 150, `StartupEffects` = `GE_Enemy_OreBeetle_Shell`(Infinite, `DamageReduction` Add = CT `OreBeetle.ShellReduction`), `StartupAbilities` = `GA_Enemy_OreBeetle_Melee`(`UEnemyMeleeGA`: 준비 0.55·회복 0.7·쿨 1.3)·`GA_Enemy_OreBeetle_ShellBreak`(`UEnemyReactGA`: 트리거 `Event.Hit.Finisher`, `GE_Enemy_OreBeetle_ShellRemove` 제거, 1회), `HitReactComp`(경직 0.3·밀림 25/0.15) |
| `/Game/RA/Enemy/MineBat/BP_EnemyMineBatChar` | `AEnemyChar` | 동굴 날벌레(이전 이름 광산 박쥐). `MI_Enemy_MineBat`(자주색, 스케일 0.75), `Team.Enemy`, `DT_Enemy_MineBat_Stats`(HP 35·ATK 9·SPD 360), `DT_Enemy_MineBat_Drop`(`Item:BatFang` 0.75, 1~2), `BT_Enemy_Chase`, `AttackRange` 450, `GA_Enemy_MineBat_Charge`(`UEnemyChargeGA`: 준비 0.15·돌진 500/0.3·회복 0.6·쿨 1.2, `SelfEffectsOnHit` = `GE_Enemy_MineBat_HitHeal` Instant `Healing` + `SetByCaller.Magnitude` 1), `HitReactComp`(경직 0.4·밀림 50/0.15) |
| `/Game/RA/Enemy/MineSpider/BP_EnemyMineSpiderChar` | `AEnemyChar` | 광산 거미. `MI_Enemy_MineSpider`(암녹색, 스케일 0.85), `Team.Enemy`, `DT_Enemy_MineSpider_Stats`(HP 50·ATK 10·SPD 340), `DT_Enemy_MineSpider_Drop`(`Item:SpiderLeg` 0.8, 1~2), `BT_Enemy_Orbit`, `AttackRange` 250, `GA_Enemy_MineSpider_Slam`(`UEnemyChargeGA`: 준비 0.3·돌진 250/0.22·회복 0.5·쿨 1.5), `HitReactComp`(경직 0.4·밀림 45/0.15) |
| `/Game/RA/Enemy/WebSpider/BP_EnemyWebSpiderChar` | `AEnemyChar` | 거미줄 거미. `MI_Enemy_WebSpider`(연청백색, 스케일 0.85×0.85×0.9), `Team.Enemy`, `DT_Enemy_WebSpider_Stats`(HP 40·ATK 8·SPD 300), `DT_Enemy_WebSpider_Drop`(`Item:ToughWeb` 0.9), `BT_Enemy_Ranged`, `AttackRange` 800, `GA_Enemy_WebSpider_Web`(`UEnemyProjectileGA`: `BP_Enemy_WebSpider_Web` 흰 구체 900/1000, `TargetEffects` = `GE_Enemy_WebSpider_Slow` HasDuration `SetByCaller.Duration` 2·`MoveSpeed` MultiplyCompound CT `WebSpider.SlowRatio`·부여 태그 `Status.Slow`·1중첩 갱신), `HitReactComp`(경직 0.4·밀림 45/0.15) |
| `/Game/RA/Test/012_MineEnemies/GM_Test_MineEnemies` | `ARAGM` | `DefaultPawnClass` = `BP_PlayerChar`, `PlayerControllerClass` = `PC_Player`(재사용) |
| `/Game/RA/Test/012_MineEnemies/Lvl_Test_MineEnemies` | (레벨) | GameMode Override = `GM_Test_MineEnemies`. 던전 없이 평지(엔진 큐브 7000×7000, 윗면 Z 0)·`NavMeshBoundsVolume`(원점, 8000×8000×1000)·`PlayerStart`(-700, 0, 92)·조명. +X 쪽에 1400×1400 방 5개(Y -2800·-1400·0·1400·2800, X 300~1700, 높이 300 큐브 벽, 복도 쪽 가운데 400 입구)를 나란히 두고 방 가운데(X 1000)에 벌레·딱정벌레·박쥐·거미·거미줄 거미를 1마리씩, 입구 위에 영문 이름 `TextRenderActor`(`Label_<적>`)를 세웠다. 벽이 시야를 막아 들여다본 방의 적만 반응한다. 적 무리 키는 던전 없음 기본 키 하나라 5마리를 다 잡아야 전투 보상을 판정한다(사용자 결정: 테스트는 시드 없이 분리 배치) |
| `/Game/RA/Test/002_DungeonGrid/GM_Test_DungeonGrid` | `ARAGM` | `Lvl_Test_DungeonGrid` Override. Pawn·PC는 본편 것을 재사용 |
| `/Game/RA/Test/002_DungeonGrid/Lvl_Test_DungeonGrid` | (레벨) | `Template_Default` 복제, 바닥 제거. `ADungeonGridAct` 하나(원점, `Dungeon` = `DA_Dungeon_OldMine`, `MapSeedOverride` 12345, `RunSeed` 0) |

- `Content/TopDown/` 블루프린트(`BP_TopDownGameMode`·`BP_TopDownController`·`BP_TopDownCharacter`)는 더 이상 쓰지 않지만 수정하지 않았다. 템플릿 블루프린트는 재부모화하지 않는다.
- `/Game/TopDown/Lvl_TopDown`은 쓰지 않으며 건드리지 않는다(사용자 결정). 자체 GameMode Override(`BP_TopDownGameMode`)가 있어 `GlobalDefaultGameMode`가 적용되지 않는다. 플레이어 전투는 `Lvl_Test_PlayerMoveCombo`에서 확인한다.
- 몽타주 섹션 이름은 `UWeaponDefinitionDA::Steps[].SectionName`과만 맞으면 된다. 섹션 링크가 있어도 `UComboAttackGA`가 다음 입력이 없을 때 `Montage_SetNextSection(현재, None)`으로 끊는다.

### 클래스별 역할

| 클래스 | 위치 | 역할 |
| :--- | :--- | :--- |
| `ACombatChar` | `Public/Character/CombatChar.h` | ASC(`UAbilitySystemComponent`)와 `UStatAttrSet`을 소유한다. `BeginPlay`에서 `Super::BeginPlay`보다 먼저(룬 컴포넌트가 능력치 초기화 뒤에 중첩 GE를 걸도록) ASC 초기화 → `InitStatsTable`로 능력치 초기화 → `DefaultOwnedTags`(진영 등) 루스 태그 → `StartupAbilities` 부여 → `StartupEffects` 적용 순서로 진행한다(진영 태그는 M2-1 구조, 본문 T009). 체력이 0이 되면 `State.Dead` 태그를 붙이고 `HandleDeath()`를 한 번 호출한다. `MoveSpeed` 변경은 `MaxWalkSpeed`에 반영한다. 피격 반응 `HitReactComp`(`UHitReactComp`) 기본 서브오브젝트. `Damage` 메타 속성 변경 콜백에서 `GEModData`의 `OriginalInstigator`를 `LastDamageInstigator`로 기록한다(`GetLastDamageInstigator`, `HandleDeath`보다 먼저, T014). `MoveBlockedTags` 중 하나가 ASC에 있는 동안 `MaxWalkSpeed` = 0(땅 위면 즉시 멈춤), 빠지면 `MoveSpeed` 값으로 되돌린다. 입력은 계속 받아 회피 방향이 살아 있고 루트 모션 소스(회피·넉백·피격 밀림)는 영향이 없다. `APlayerChar` 기본값 = `Ability.Combo`(공격 중 제자리, 2026-11-26 사용자 결정). |
| `AEnemyChar` | `Public/Enemy/EnemyChar.h` | 적 공용 기반(구조 M2-4, 본문 T015). 적 한 종 = 이 클래스를 상속한 BP 하나(능력치·공격 GA·패시브 GE·피격 반응·AI 수치·BT·드롭 테이블). 기본 `AIControllerClass` = `AEnemyAIC`, `AutoPossessAI` = PlacedInWorldOrSpawned. `BeginPlay`: `UEnemyEncounterSubsys::RegisterEnemy`, `ActionBlockedTags` 태그 이벤트 → 붙으면 `Ability.EnemyAttack` 취소 + 이동 정지. `CanAct`(살아 있고 차단 태그 없음), `CombatTarget`(BT 서비스가 정함, 공격 GA가 방향에 씀). `HandleDeath`: 어빌리티 취소·AI 정지·이동/캡슐 충돌 끄기 → `OnEnemyDied`(BP) → `GetLastDamageInstigator()`에 `Event.Rune.EnemyKill`(같은 진영 제외) → `SpawnDrops`(`DropTable` → `ALootDropAct`) → `NotifyEnemyDied` → `DeathLifeSpan` 후 제거. 죽지 않고 사라지면(층 이동) `UnregisterEnemy`. 거리 조절 수치 `RetreatDistance`(0 = 물러나지 않음)·`KeepDistance`·`OrbitDistance`·`OrbitAngleStep`(`Enemy|AI|Positioning`), 게터는 각도 외에 현재 던전 정의 `EnemyPositioningScale`을 곱한다(`GetPositioningScale`, 던전 없으면 1). BT 노드에 거리 상수를 두지 않는다. |
| `AEnemyAIC` | `Public/AI/EnemyAIC.h` | 적 공용 AI 컨트롤러(본문 T015). `OnPossess`에서 폰의 `BehaviorTree` 실행, `OnUnPossess`에서 정지. |
| `UEnemyTargetBTS` | `Public/AI/EnemyTargetBTS.h` | BT 서비스(0.1초, 본문 T015). 플레이어 폰을 `DetectRadius`(+시야)에서 잡고 `LoseTargetRadius`에서 놓는다 → `TargetActor`·`TargetDistance`·`InAttackRange`(≤ `AttackRange`)·`CanAct`·`IsAttacking` 키와 `SetCombatTarget`. 행동 가능하고 공격 중이 아니면 목표에 `SetFocus`, 아니면 `ClearFocus`. `TooCloseKey`(블랙보드에 있을 때만) = 목표가 있고 거리 < `GetRetreatDistance()`. |
| `UEnemyAttackBTT` | `Public/AI/EnemyAttackBTT.h` | BT 태스크(본문 T015). `AbilityTag`(기본 `Ability.EnemyAttack`) 어빌리티를 활성화하고 `OnAbilityEnded`까지 기다린다(취소 = 실패). 중단되면 그 어빌리티를 취소한다. 바로 못 쓰면(쿨다운) `bWaitUntilReady`(기본 true)일 때 제자리에서 기다렸다가 다시 시도하고, 기다리는 중 `WaitWhileKey`(기본 `InAttackRange`)가 false거나 행동 불가면 실패한다. 쿨다운 동안 다가가기 가지로 넘어가 플레이어에게 붙는 문제(거미줄 거미)를 막는다(2026-11-26). |
| `UEnemyRepositionBTT` | `Public/AI/EnemyRepositionBTT.h` | BT 태스크(본문 T015). 목표 기준 `Orbit`(방위각 + `AngleStep`) 또는 `KeepDistance`(목표 → 자신 방향) 지점을 `Distance`에 잡고 내비에 투영해 `MoveLocation` 키에 쓴다. 이동은 표준 MoveTo. 거리·각도는 `bUseEnemyValues`(기본 true)면 적 데이터(`GetOrbitDistance`·`GetOrbitAngleStep`·`GetKeepDistance`), 아니면 노드 값. |
| `UEnemyEncounterSubsys` | `Public/Subsystem/EnemyEncounterSubsys.h` | 칸별 적 무리(본문 T015). 키 = (현재 층, 칸), 던전이 없으면 기본 키 하나. 마지막 적이 죽으면 `OnEncounterCleared` → 던전 정의 `CombatRewardChance`·`bCombatRewardRoomsOnly`로 전투 보상 판정(키당 출정 1회, `RunSeed` 난수열) → `URuneChoiceSubsys::RequestCombatRewardChoice`(다른 3지선다가 열려 있으면 `OnRuneChoiceResolved`까지 대기). |
| `UHitReactComp` | `Public/Component/HitReactComp.h` | 피격 반응(ACombatChar 공용, 본문 T014). `Event.Stat.Damaged`(지속 피해 `Effect.Hit.NoReact` 제외) → 몽타주 `HitMontage`(시퀀스면 `HitAnimSlot` 동적 몽타주) → 경직 `State.Staggered`(`StaggerDuration`, `CancelAbilityTags`) → 밀림(`PushDistance` × 피해 GE의 `SetByCaller.PushScale`(`UStatAttrSet::GetDamagePushScale`, 없으면 1) / `PushDuration`, `SkipPushTags` 기본 `Status.Knockback`) → 히트 스톱(`HitStopDuration`·`HitStopTimeDilation`) → 무적 `State.Invincible`(`InvincibleDuration`) + 메시 깜빡임(`BlinkInterval`) → `OnHitReacted`/`ReceiveHitReacted`. `SuperArmorTags`(기본 `State.StaggerResist`)면 몽타주·경직·밀림 생략. 기본값은 모두 0(반응 없음), BP에서 켠다. 피격 후 역경직 `AttackBlockDuration`(표시 이름 Hit Recovery Duration, 맞을 때마다 `State.HitRecovery`를 그 시간 동안 붙임, 슈퍼 아머면 생략) — `AEnemyChar::ActionBlockedTags`에 있어 이동·공격을 모두 멈추고 끝나면 BT가 다시 행동한다(광산 5종 1.2초, 2026-11-26 사용자 결정). |
| `UHitStopSubsys` | `Public/Subsystem/HitStopSubsys.h` | 전역 시간 배율 히트 스톱(본문 T014). `RequestHitStop(시간, 배율)`, 실제 시간 `FTSTicker`로 복구, 겹치면 낮은 배율·늦은 끝. |
| `UEnemyTelegraphSubsys` | `Public/Subsystem/EnemyTelegraphSubsys.h` | 적 공격 경로 표시 스폰·제거(2026-11-26 사용자 결정). `ShowTelegraph(클래스, 주인, 바닥 위치, 방향, 시작, 길이, 폭, 남은 시간)`이 월드 고정 위치에 `AEnemyTelegraphAct`를 스폰하고(적에게 붙이지 않음) `SetShape`, `HideTelegraph`로 지운다. 월드 정리 때 남은 표시를 지운다. |
| `RACombat` | `Public/GAS/RACombatUtils.h` | 공격 대상 판정 함수(본문 T014). `IsSameTeam`(둘 다 `Team.*`가 있고 겹침), `IsValidAttackTarget`(유효·자신 아님·죽지 않음·같은 진영 아님). |
| `UEnemyAttackGA` | `Public/GAS/Ability/EnemyAttackGA.h` | 적 공격 기반(본문 T016). `Ability.EnemyAttack`, 차단 태그 = 적 행동 정지 태그. 쿨다운(`Cooldown`), 활성화 순간 목표 방향 고정(`ClearFocus`), 연출 몽타주, `ApplyHitToTarget`(대상당 1회, 팀 필터 → 피해 GE `DamageMultiplier` → `TargetEffects` → `SelfEffectsOnHit`). 파생: `UEnemyMeleeGA`(준비 → 구 스윕 → 회복), `UEnemyChargeGA`(준비 → `RootMotionSource_ConstantForce` 돌진·접촉 판정·벽/첫 명중 정지 → 회복), `UEnemyProjectileGA`(준비 → `AEnemyProjectileAct` 발사 → 회복). 공격 모션 `Attack Animation`: 몽타주는 `Montage_Play`, 시퀀스는 `PlaySlotAnimationAsDynamicMontage`(`AttackAnimSlot` 기본 `DefaultSlot`), `AttackAnimDelay` 뒤 `AttackAnimPlayRate`로 재생하고 끝날 때 멈춘다. 준비 중 뒷걸음(모든 적 공격 공통, `Enemy Attack|Windup`): 활성화 순간 목표 거리를 재서 `WindupBackstepDistance` + (거리 < `MinAttackStartDistance`면 `CloseBackstepDistance`), 최대 `MaxWindupBackstep`만큼(한 번만 정함) `BackstepTime`(0이면 WindupTime 전체) 동안 목표 → 자신 방향으로 루트 모션으로 물러나며 목표를 바라보고, 뒷걸음이 끝나 멈추는 순간(뒷걸음이 없으면 활성화 순간) `LockAimAndShowTelegraph`가 목표의 지금 위치로 방향을 고정하고 `GetTelegraphShape` 범위(`GetLockedAttackLength`)를 `UEnemyTelegraphSubsys`로 표시한다(2026-11-26 사용자 결정: 멈춘 뒤 공격 직전에 보여 준다). 준비가 끝나는 순간(돌진·발사·휘두르기) 파생 클래스가 `EndWindup`(아직 고정 전이면 고정, 뒷걸음 정지, `bReaimAfterWindup`이면 재조준 — 기본 false)을 부른다. 돌진 거리는 고정 순간의 표시 길이를 그대로 쓴다(T041: 판정 기준 위치 `GetAttackOrigin` = 고정 순간 위치, 돌진은 `MoveToForce`로 도착점까지 가서 거리로 끝냄). 로그 `[EnemyAI] ... aim locked`·`charge end`(달린 거리·멈춘 이유)·`charge interrupted`. 남은 준비 시간은 제자리 멈춤(공격 전 딜레이), 공격 후 딜레이는 `RecoveryTime`. 거미줄 거미는 5m보다 가까우면 쏘기 전에 0.5초 동안 2.5m 한 번 물러나 0.5초 멈췄다 쏜다("한 번 물러난 뒤 공격", 2026-11-26 사용자 결정). BT의 `TooClose` 물러나기는 거미줄 거미 `RetreatDistance` = 0으로 껐다(이중으로 물러나지 않게). |
| `AEnemyProjectileAct` | `Public/Enemy/EnemyProjectileAct.h` | 적 투사체(본문 T016). 틱 sweep 직선 이동(`Speed`·`MaxDistance`), ASC 대상은 쏜 GA의 `HandleProjectileHit`(팀·중복 필터)로 판정, 벽에 막히면 제거. |
| `UEnemyReactGA` | `Public/GAS/Ability/EnemyReactGA.h` | 적 이벤트 반응(본문 T016). BP `AbilityTriggers`로 발동 → `SelfEffect` 자기 적용(`MaxActivations`). 광석 딱정벌레: `Event.Hit.Finisher` → 껍질 제거 GE. |
| `ALootDropAct` | `Public/Item/LootDropAct.h` | 바닥 부산물(본문 T015). `InitializeDrop(ItemId, Count)`, 겹침 구 `PickupSphere`(E 범위), 기본 모습 구체. 획득(M2-5, 본문 T019): `IInteractIntf` E → `UInventoryComp::TryPickup`, `SetCount`(일부만 주웠을 때). |
| `UItemDefinitionDA` | `Public/Data/ItemDefinitionDA.h` | 아이템 정의(M2-5, 에셋 타입 `Item`). 분류·스택·출정당 한도·판매/구매가·사용 어빌리티(`IsUsableConsumable` = 소비 분류 + `UseAbility`. 아이템마다 고정하던 퀵슬롯 번호는 2026-11-30 제거). `Resolve(ItemId)`(본문 T019). |
| `UInventoryComp` | `Public/Component/InventoryComp.h` | 탐사 배낭·안전 주머니(M2-5, 본문 T019). `AddItem`·`TryPickup`·`ReplaceWithDrop`·`DiscardSlot`·`MoveSlot`·`UseQuickSlot`·`UseSlot`·`SetSlotBonus`·`GetSnapshot`, `OnInventoryChanged`·`OnPickupBlocked`. 거점 동기화(M3-4): `BindTownInventory`·`PullFromTown`·`IsTownSynced`, 동기화 중 변경은 `UTownSubsys::SetCarriedInventory`로 보내고 버리기는 창고로. 출정이면 `FExpeditionLaunch::Inventory`를 칸 그대로 넣는다. 칸 수는 `BaseBackpackSlots`·`BaseSafePouchSlots`(BP 기본값), 테스트용 `TestStartingItems`. 로그 `[Inventory]`. |
| `UItemUseGA` | `Public/GAS/Ability/ItemUseGA.h` | 소비 아이템 사용 기반(M2-5, 본문 T020). `Ability.Item`, `State.Dead`면 막힘, SourceObject = 아이템 정의. 파생 `UItemEffectGA`(자기 GE + SetByCaller), `UItemReturnGA`(던전에서만, `FinishExpedition(폰, true)`), `UItemFlareGA`(던전에서만, `RevealRadius` 칸 `RevealCells` + 선택 빛 액터, 없으면 점광원). |
| `UInventorySlotWdgt` | `Public/Widget/InventorySlotWdgt.h` | 배낭 칸 하나(`WBP_Inventory_Slot`, 본문 T021). `SetSlot`(아이콘·개수), `SetSelected`, 클릭 `OnSlotClicked`, 끌기 `UInventorySlotDDO`(`DragVisualClass`), 다른 칸을 놓으면 `MoveSlot`. `SetDragEnabled(false)`면 끌 수 없다. |
| `UInventoryDiscardZoneWdgt` | `Public/Widget/InventoryDiscardZoneWdgt.h` | 버리기 구역(`WBP_Inventory_DiscardZone`, 본문 T021). 지도 Overlay에 덮어 두고, 칸을 놓으면 `DiscardSlot`. 끄는 동안 위에 있으면 `HighlightFrame` 표시. |
| `UInventoryReplaceWdgt` | `Public/Widget/InventoryReplaceWdgt.h` | 가득 찼을 때 교체 팝업(`WBP_Inventory_Replace`, 본문 T021). `Open(인벤토리, Drop)` → 칸 클릭 = `ReplaceWithDrop`, 취소 = 바닥에 남김 → `OnReplaceClosed`. |
| `FEnemyDataRow` | `Public/Data/EnemyDataRow.h` | 적 한 종의 수치 한 줄(능력치·AI 거리·피격 반응·공격 공통·뒷걸음·모션·돌진·근접·투사체). `AEnemyChar::EnemyData` → `ApplyEnemyData`(BeginPlay, `UHitReactComp::ApplyEnemyTuning`, 능력치는 `SetNumericAttributeBase`, Health = MaxHealth), 공격 GA `ApplyEnemyData`(활성화마다, 파생 클래스가 자기 수치를 더 덮어씀). 옛 광산 `DT_Dungeon_OldMine_EnemyData` ← `Data/01_OldMine/EnemyData.csv`. |
| `AEnemyTelegraphAct` | `Public/Enemy/EnemyTelegraphAct.h` | 적 공격 경로 표시. `ShapeMesh`(BP: 엔진 Plane + `M_Enemy_Telegraph` 반투명 Unlit, `Color`·`Opacity`)를 `SetShape(시작, 길이, 폭, 남은 시간)`으로 늘린다. 공격 GA가 조준을 고정하는 순간 `UEnemyTelegraphSubsys`로 적 발밑 월드 위치에 스폰하고(붙이지 않음) 판정 순간(돌진은 돌진 끝) 지운다. BP 이벤트 `OnTelegraphShown`. |
| `FEnemyDropRow` | `Public/Data/EnemyDropRow.h` | 드롭 한 줄: `ItemId`(`FPrimaryAssetId` "Item:<이름>", 아이템 정의는 M2-5), `Chance`, `MinCount`·`MaxCount`. 원본 CSV `Content/RA/Data/Enemy/`. |
| `UStatAttrSet` | `Public/GAS/StatAttrSet.h` | `Health`, `MaxHealth`, `Shield`, `AttackPower`, `DamageReduction`, `MoveSpeed`, `FinisherAttackSpeed`(기본 1), `DodgeCooldownRate`(기본 1, 회피 쿨다운 배율)·`MarkDetectRadius`(표식 탐지 반경 cm, 12-03)와 메타 속성 `Damage`·`Healing`. `Damage`에 들어온 피해를 방어막 → 체력 순서로 깎고, `Healing`은 체력을 최대 체력까지 올린다. 피해량 계산(감소율 적용 등)은 EC에서 하고, 이 클래스는 적용만 한다. 능력치 이벤트(M2-1, 본문 T009): 피해 시 `Event.Stat.Damaged`, 방어막이 0이 되면 `Event.Stat.ShieldBroken`(크기 = 최고치), 초과 회복 시 `Event.Stat.Overheal`(크기 = 넘친 양)을 자기 액터에 보내고, 방어막이 있는 동안 `State.Shielded`를 붙인다. `Event.Stat.Damaged`의 `InstigatorTags`에 피해 GE 스펙의 에셋 태그 전부를 넣는다(M2-4, 피격 반응 필터용). |
| `RATags` | `Public/GAS/RAGameplayTags.h` | 네이티브 GameplayTag 모음. 새 태그는 이 파일과 `.cpp`에만 추가한다. |
| `ARAPC` | `Public/Framework/RAPC.h` | WASD 이동(카메라 Yaw 기준), 룬 3지선다 위젯 표시(`RuneChoiceWidgetClass`, `OnRuneChoiceRequested`/`Resolved`, 떠 있는 동안 전투 입력 무시, 본문 T011), Space 회피(`Ability.Dodge` 활성화), 좌클릭 공격. Esc(`CloseUIAction`) = 지도가 떠 있으면 닫고 아니면 교체 팝업 취소(3지선다는 닫지 않음), 3지선다가 열리면 지도를 닫는다(`bCloseMapOnRuneChoice`, 2026-11-30). 마우스(`LookAction`)로 컨트롤러를 돌리는 3인칭(2026-12-03, 위 "3인칭 전환과 레이더"): 감도 `LookSensitivity` × 옵션 배율, Pitch `CameraPitchMin`~`Max`, 폰을 잡을 때 `InitialCameraPitch`. 공격은 클릭한 순간의 카메라 Yaw(`GetAimYaw`)로 나간다: 콤보 시작 시 폰을 그 방향으로 돌린 뒤 활성화하고(`AimTurnBlockedTags`·회피 중이면 돌리지 않음), 다음 타 예약 시 `Event.Input.Attack`의 `EventMagnitude`에 그 Yaw를 담는다. 커서는 커서 화면(`IsCursorScreenOpen`)이 떠 있을 때만 보이고(`ApplyUIInputMode`), 닫으면 `ApplyGameInputMode`(GameOnly·커서 숨김). 공격은 소유자에게 `Ability.Combo` 태그가 없으면 콤보를 시작하고, 있으면 `Event.Input.Attack`을 보내 다음 타를 예약한다. 입력 에셋은 블루프린트 기본값에서 지정한다. 테스트용 콘솔 명령(Shipping 제외): `RuneSet <이름...>`(장착 룬 교체)·`RuneAddTemp <이름>`·`RuneClear`·`RuneList`. 룬은 에셋 타입 `Rune`에서 에셋 이름 또는 마지막 `_` 뒤 이름(`Fire`)으로 찾는다. 거점(M2-3): `bCombatInputEnabled`·`bMapInputEnabled`(거점 PC BP는 false, `SetCombatInputEnabled`로 연습장에서 켠다), `HUDWidgetClasses`(늘 띄우는 위젯), 시설 화면 `OpenFacilityScreen`·`CloseFacilityScreen`(Esc가 가장 먼저 닫는다). 구출 사망·결과창(M2-6, 본문 T031): `HandlePawnDied`(UI 닫기·입력 무시·`DeathNoticeClass`), `OpenReportScreen`·`CloseReportScreen`(`ReportWidgetClass`, BeginPlay에 `HasLastReport`면 연다). M3-4: 튜토리얼 건너뛰기 `SkipTutorialAction`(T), 거점 인벤토리 동기화 `bSyncTownInventory`(`BindInventory`에서 `BindTownInventory`). |
| `UWeaponDefinitionDA` | `Public/Data/WeaponDefinitionDA.h` | 무기 하나 = 에셋 하나. 콤보 몽타주(비우면 타별 애니메이션 `Animation`·`AnimPlayRate`·`HitTime`·`NextTime`과 `StepAnimSlot`, `UsesStepAnimations`·`HasPlayableCombo`, 2026-12-12), 타별 설정(`FWeaponComboStep`: 섹션 이름, 피해 배율, 판정 오프셋·길이·반지름, 피니시 여부, 밀림 배율 `PushScale` → 피해 GE `SetByCaller.PushScale`), 피해 GE. `ACombatChar::EquippedWeapon`으로 장착한다. 타별 타격감(`Combo|Impact`, 2026-11-26 사용자 결정): 그 타가 진영이 있는 적에게 하나라도 맞으면 휘두름당 한 번 히트 스톱(`ImpactHitStopDuration`·`ImpactHitStopTimeDilation` → `UHitStopSubsys`)과 카메라 줌(`ImpactCameraZoomRatio`·`InTime`·`OutTime` → `APlayerChar::PlayImpactZoom`, 붐 길이를 실제 시간으로 당겼다 되돌림). 기본 0 = 없음. 망치는 3타에 넣는다(0.06초·배율 0.1, 줌 10%·0.05/0.25초). |
| `UComboAttackGA` | `Public/GAS/Ability/ComboAttackGA.h` | 장착 무기의 몽타주를 첫 타부터 재생. `Event.Input.Attack`으로 다음 타 예약, `Event.Combo.Hit` 시점에 구 스윕 판정 → 대상별 피해 GE 적용(`SetByCaller.DamageMultiplier`) → 자신에게 룬 훅(`Event.Rune.BasicHit` 또는 `ComboFinisherHit`) 전송. 판정은 `HitObjectTypes`(기본 Pawn·WorldDynamic) 중 ASC가 있는 액터가 대상이고, 룬 훅 Payload의 `EventMagnitude`에 그 타의 피해 배율을 넣는다. `Event.Combo.Next` 시점에 예약이 있으면 다음 섹션, 없으면 현재 섹션에서 끝낸다. 진행 중에는 `Ability.Combo` 태그를 가진다. 방향 고정(모든 공격 공통): 활성화 순간 `State.AimLocked`(루스 태그)를 붙여 클릭한 방향으로 고정한다. 다음 타 예약 입력의 `EventMagnitude`(클릭 순간의 조준 Yaw)를 기억했다가 다음 타가 시작될 때 그 방향으로 돌린다. 어빌리티가 끝나면(완료·취소) 뗀다. 팀 필터(M2-4, 본문 T014): `bIgnoreSameTeam`이면 `RACombat::IsValidAttackTarget`으로 같은 진영·죽은 대상을 뺀다. 피니시 타는 피해 스펙에 동적 태그 `Effect.Hit.Finisher`를 붙이고 맞은 액터에 `Event.Hit.Finisher`를 보낸다. 타별 대시(M2-2, 본문 T023): 첫 타와 예약된 다음 타가 시작될 때 그 타의 `DashDistance` > 0이면 조준 방향으로 `DashDistance / DashDuration` 속도의 `ApplyRootMotionConstantForce`(끝 속도 제한, 이전 대시 태스크는 끝냄). 망치는 거리 0이라 대시 없음. |
| `UDodgeGA` | `Public/GAS/Ability/DodgeGA.h` | 마지막 입력 방향(없으면 정면)으로 루트 모션 이동. 캐릭터 방향은 바꾸지 않는다. 이동 중 `State.Dodging`, 진행 중인 콤보 취소. 쿨다운 GE에 `SetByCaller.Duration`으로 시간을 넘긴다. 거리·시간·쿨다운은 블루프린트 기본값. 진행 중(과 끝난 뒤 겹침이 풀릴 때까지 최대 `MaxExtraIgnoreTime`) 캡슐이 `IgnoredChannelsWhileDodging`(기본 Pawn)을 무시한다(2026-12-03). |
| `UStatDamageEC` | `Public/GAS/Effect/StatDamageEC.h` | 최종 피해 = (공격자 `AttackPower` × `SetByCaller.DamageMultiplier` + `SetByCaller.Damage`) × (1 − 대상 `DamageReduction`). 고정 피해만 있으면 배율 0(M2-1, 본문 T009). 대상이 `State.Dodging`이면 0. 결과를 대상의 `Damage` 메타 속성에 더한다. 대상이 `State.Invincible`(피격 후 무적, M2-4)이어도 0. |
| `UComboEventAN` | `Public/Animation/ComboEventAN.h` | 몽타주의 지정 시점에 소유자에게 `EventTag`(Event.Combo.Hit / Event.Combo.Next) GameplayEvent를 보낸다. |
| `UDungeonDefinitionDA` | `Public/Data/DungeonDefinitionDA.h` | 던전 하나 = 에셋 하나(README 8.1). 층 구성 `Floors`(`FDungeonFloorDef`), 계단 클래스 `StairsClass`(비우면 `ADungeonStairsAct`), 귀환 지점 클래스 `ReturnClass`(비우면 `ADungeonReturnAct`), 출정 레벨 `DungeonLevel`. `GridPresetTable`(`FDungeonGridPresetRow`: 비중·격자 크기·입구·칸 수·굽음·고리·금 간 벽 수와 최소 우회 거리·필수 칸 거리·방 확률·선택 표식 수·적/발견물 확률), `MapSeed`(0이면 출정마다 무작위), `CellSize`, `Modules`(칸 역할별 모듈 클래스·비중·`bIsRoom`), `CrackedWallClass`, `MarkTable`(`FDungeonMarkRow`), `EnemyTable`·`DiscoveryTable`(`FDungeonSpawnRow`), `SpawnAreaRatio`·`SpawnHeight`, 지도 판매가 계수 `GoldPerVisitedCell`·`GoldPerSurveyedMark`·`GoldPerOpenedWall`, 재출정 때 부순 벽 유지 `bKeepOpenedWallsInMap`, `bRoomEnterOnRevisit`, 3지선다 후보 풀 `RuneChoicePool`과 출정당 전체 리롤 횟수 `RuneChoiceRerolls`(기본 2). `GetDisplayNameSafe`로 소프트 참조의 표시 이름(비면 에셋 이름)을 반환하며, 던전 이름을 코드에서 참조하지 않는다. 전투 보상 `CombatRewardChance`(기본 0.5)·`bCombatRewardRoomsOnly`(M2-4, `UEnemyEncounterSubsys`가 읽는다). 적 거리 조절 배율 `EnemyPositioningScale`(기본 1, 적의 물러남·유지·둘레 거리에 곱함, 던전 난이도별 조정). |
| `FDungeonLayout` | `Public/Data/DungeonLayout.h` | 생성된 지형. `GridSize` 크기의 `Cells`(인덱스 = Y × 너비 + X), 입구·필수 칸 좌표, 표식 배치. 칸(`FDungeonCell`)은 역할(`Entrance`·`Corridor`·`Chamber`·`Required`, 안 쓰면 `None`), 네 변의 경계(`Wall`·`Passage`·`CrackedWall`, 북 = +X, 동 = +Y), 모듈 인덱스, `bIsRoom`, 입구 거리, 표식 행 이름을 가진다. `ToAsciiString`·`ToSignatureString`으로 지형을 비교한다. |
| `FDungeonMapRecord` | `Public/Data/DungeonLayout.h` | 이번 출정의 지도 기록. `MapSeed`, 층별 `Floors`(`FDungeonFloorRecord`: 들른 서로 다른 칸 `VisitedCells`, 조사한 표식 칸 `SurveyedMarks`, 부순 금 간 벽 `OpenedWalls`). 같은 칸·표식은 한 번만 들어간다. 판매가 = `GetTotalVisitedCells() × GoldPerVisitedCell + GetTotalSurveyedMarks() × GoldPerSurveyedMark + GetTotalOpenedWalls() × GoldPerOpenedWall (+ 의뢰 완료금)`. `GetTotalOpenedWalls`는 같은 벽을 양쪽 칸 기준으로 적은 기록을 하나로 센다. |
| `URuneDefinitionDA` | `Public/Data/RuneDefinitionDA.h` | 룬 하나 = 에셋 하나. `DisplayName`·`Icon`·`RuneTag`(Rune.*)·`MaxStack`·`StackLevels`(중첩별 설명·부여 태그·지속 GE `GrantedEffects`·후속 어빌리티 `GrantedAbilities`)·`HookEffects`(`FRuneHookEffect`: 훅 태그, 최소/최대 중첩, GE(선택), 대상 Self/HookTarget, 대상·주인 태그 조건, SetByCaller 수치(ScalableFloat, 레벨 = 중첩), `bScaleByEventMagnitude`, 동적 에셋 태그, 효과 액터 `SpawnEffectActor`·`SpawnAt`). 룬 ID = 에셋 이름. |
| `URuneCombatComp` | `Public/Component/RuneCombatComp.h` | `APlayerChar`에 붙는다. `BaseRunes` + `RunTempRunes` → `TMap<FName,int32>` 중첩(최대 `MaxStack`). 중첩 단계의 `GrantedTags`를 주인 ASC에 루스 태그로 붙이고, `GrantedEffects`(지속 GE)·`GrantedAbilities`(레벨 = 중첩, SourceObject = 룬)를 걸고, 스택이 바뀌면 중첩 수가 바뀐 룬의 부여분만 떼고 다시 건다(`RefreshStackGrants`, 룬별 `StackGrants`. 다른 룬의 후속 GA 발동 횟수·대기 타이머는 유지). 주인 ASC의 `HookEventTags`(4개 훅) GameplayEvent를 받아 룬마다 `HandleRuneHook` → 조건이 맞는 `HookEffects`를 `ApplyHookEffect`(주인·대상 태그 조건 → GE 레벨 = 중첩, SetByCaller, 동적 태그, 소스 오브젝트 = 룬 DA → 효과 액터 `ARuneEffectAct::SpawnRuneEffect`). `SetBaseRunes`·`AddRunTempRune`·`ClearRunTempRunes`·`GetStackCount`·`OnRuneStacksChanged`. 스택 변화와 발동은 `LogRune`. |
| `ACrackedWallAct` | `Public/Level/CrackedWallAct.h` | 금 간 벽. ASC·`UStatAttrSet`을 가진 공격 대상. `UDungeonSubsys::SpawnLayoutModules`가 경계 중앙에 스폰하고 `InitializeEdge(칸, 방향)`. 받은 GE의 에셋 태그에 `BreakEffectTags`(기본 `Effect.CrackedWall.Break`)가 있으면 `BreakWall` → `UDungeonSubsys::SetEdge(Passage)`(지도에 통로로 그려진다) → `OnBroken`(BP) → 제거. 크기·색은 BP 기본값. |
| `IInteractIntf` | `Public/Interface/InteractIntf.h` | 조사 키(E) 대상. `CanInteract(Pawn)`, `Interact(Pawn)` (BlueprintNativeEvent). |
| `ADungeonStairsAct` | `Public/Level/DungeonStairsAct.h` | 층 계단. `UDungeonSubsys::SpawnLayoutModules`가 아래층 계단 칸에 내려가는 계단, 2층부터 입구에 올라가는 계단을 칸 중심에 두고 `InitializeStairs(내려감, 목적 층)`. `InteractSphere` 안에서 E → `RequestFloorChange`. 기본 모습은 충돌 없는 색 판(내려감 보라, 올라감 청록). |
| `ADungeonMarkAct` | `Public/Level/DungeonMarkAct.h` | 표식 기반(`FDungeonMarkRow::ActorClass`). `UDungeonSubsys`가 스폰 뒤 `InitializeMark(칸, 행 이름)`을 부른다. `InteractSphere`와 겹친 채 E → `UDungeonSubsys::SurveyMark` → 색을 `SurveyedColor`로 바꾸고 `OnSurveyed`(BP 이벤트). 이미 조사했으면 상호작용 후보에서 빠진다. |
| `UDungeonMapWdgt` | `Public/Widget/DungeonMapWdgt.h` | Tab 지도 화면(`WBP_Dungeon_Map`). `BindWidget`(`MapGrid`·`MapInfo`)과 선택 위젯(`FloorHintText`·`NoDungeonNotice`·`UnvisitedFloorNotice`·`Backpack`). `NativeConstruct`에서 `HitTestInvisible` 설정 후 `UDungeonSubsys`의 5개 이벤트(`OnDungeonBuilt`·`OnFloorChanged`·`OnCellEntered`·`OnEdgeChanged`·`OnMarkSurveyed`)를 구독하고 `NativeDestruct`에서 해제한다. 이벤트와 `ShiftViewedFloor`(ARAPC `IA_MapFloor`, 볼 층 이동 → `MapGrid->SetViewedFloor`) 때 `RefreshInfo`가 `MapInfo->Refresh(볼 층)`을 부르고 안내(층 2개 이상)·알림(던전 없음 / 안 가 본 층)의 보이기만 정한다. 문구는 모두 WBP에 있다. |
| `UDungeonMapInfoWdgt` | `Public/Widget/DungeonMapInfoWdgt.h` | 지도 정보 패널(`WBP_Dungeon_MapInfo`, `UDungeonMapWdgt::MapInfo`). 라벨은 WBP에 미리 적은 TextBlock이고, `Refresh(층)`이 값 TextBlock(모두 `BindWidgetOptional`)만 채운다: `DungeonNameValue`·`FloorNameValue`(비면 `FloorFallbackFormat`)·`FloorNumberValue`·`NumFloorsValue`·`MapSeedValue`, 이 층 `FloorCellsValue`·`FloorMarksValue`·`FloorMarkTotalValue`(안 가 본 층이면 `FloorStatsPanel` 숨김), 전체 `TotalCellsValue`·`TotalMarksValue`·`OpenedWallsValue`, 값어치 `TotalGoldValue`·`CellGoldValue`·`MarkGoldValue`·`WallGoldValue`(`UExpeditionSubsys::EvaluateMap`, 의뢰금 0). `CurrentFloorMark`는 보는 층이 현재 층일 때만 보인다. 던전이 없으면 패널 전체를 숨긴다. |
| `UDungeonMapGridWdgt` | `Public/Widget/DungeonMapGridWdgt.h` | Tab 지도의 지형 그림(`WBP_Dungeon_MapGrid`). `ForceVolatile(true)`로 `NativePaint`에서 매 프레임 지형만 그린다(방문 칸·통로·금 간 벽·조사한 표식 기호와 이름·현재 칸 강조·플레이어 위치 점, 북 +X 위). `SetViewedFloor`로 지정된 층의 `FindFloorLayout`·`FindFloorRecord`를 읽으며, 표식 아이콘 브러시만 캐시한다. 색·여백·비율은 WBP 클래스 기본값에서 조정한다. 탐지 조명탄 등으로 드러냈지만 방문하지 않은 칸은 방문 칸 색에 `RevealedCellOpacity`(기본 0.4, `EditDefaultsOnly`)를 곱해 흐리게 그린다(T020, 요청서가 허용한 예외 수정 — 2026-11-30 Claude 검토 완료). |
| `UBackpackWdgt` | `Public/Widget/BackpackWdgt.h` | 탐사 배낭 화면(`WBP_Backpack`, M2-5 본문 T021). 소유 폰의 `UInventoryComp::OnInventoryChanged`에서만 `RefreshBackpack`: `SlotContainer`·`SafePouchContainer`에 `SlotWidgetClass`(`WBP_Inventory_Slot`) 칸을 칸 수만큼 맞추고(재사용) 내용을 채운다. 칸 선택, 버튼 `DiscardButton`·`MoveButton`(선택이 있을 때)·`UseButton`(쓸 수 있는 소모품이면), 선택 아이템 이름·설명. 끌어서 옮기기·버리기는 칸·버리기 구역이 처리한다. 인벤토리가 없으면(미리보기) `BackpackSlotCount`·`SafePouchSlotCount` 빈 칸. |
| `UQuickSlotBarWdgt` | `Public/Widget/QuickSlotBarWdgt.h` | 기본 HUD 퀵슬롯 바(`WBP_HUD_QuickSlotBar`, 2026-11-30 사용자 결정). `ARAPC`가 BeginPlay에 `QuickSlotBarClass`로 만들어 늘 띄우고 `BindInventory` 때 폰의 인벤토리에 묶는다. `OnInventoryChanged`에서만 `Refresh`: `SlotContainer`에 퀵슬롯 칸 수만큼 `SlotWidgetClass`(`WBP_Inventory_Slot`, 끌기 끔)를 맞추고 `SetSlot(QuickSlot, 번호, 내용)`. 마우스를 받지 않는다(HitTestInvisible). |
| `UDungeonSubsys` | `Public/Subsystem/DungeonSubsys.h` | **필요할 때 짓기(2026-12-07):** `bSpawnModulesOnDemand`면 모듈·칸 액터를 보일 칸만 짓는다(위 "칸 모듈 필요할 때 짓기"). **생성:** `GenerateLayout(정의, MapSeed)`가 프리셋을 고르고 입구에서 나무 모양으로 칸을 넓혀(모든 칸이 일반 통로로 입구와 연결) 고리 통로를 더한 뒤, 일반 통로로 돌아가는 거리가 `MinCrackedWallDetour` 이상인 이웃 쌍에만 금 간 벽을 둔다. 필수 표식 수만큼 입구에서 먼 칸을 필수 칸으로 정하고 나머지는 방/통로로 나눈다. 모듈·표식은 보조 난수열로 고른다. 선택 표식은 **비복원 추출**이라 한 지형에 같은 표식이 두 번 나오지 않는다. `GeneratePlacements(정의, 지형, RunSeed)`는 입구를 뺀 칸에 적·발견물을 놓는다. **배치:** `BuildDungeon`이 칸마다 모듈을, 금 간 벽·표식·귀환 지점(1층 입구)·적·발견물 액터를 스폰하고 지형 그림과 CRC를 `LogDungeon`에 남긴다. **재출정:** `BuildDungeonWithMap`이 `CarriedRecord.MapSeed`로 지형을 고정하고 새 `RunSeed`를 쓰며, 1층을 짓기 전에 층별 `VisitedCells`·`SurveyedMarks`를 복원하고 기록이 있는 층의 지형을 미리 캐시한다(`bKeepOpenedWallsInMap`이면 `OpenedWalls`도 복원해 그 벽을 통로로 짓고, 캐시한 층 지형에도 적용). **칸 진입:** 매 틱 플레이어 폰의 칸을 확인해 바뀌면 방문 기록(`FDungeonMapRecord::VisitedCells`) → `OnCellEntered(칸, 첫 방문)` → 방(`bIsRoom`)이면 폰에 `Event.Rune.RoomEnter` GameplayEvent(기본은 출정마다 방당 1회, `RunEnteredRooms`로 판단). **조회:** `GetCell`, `CellToWorld`, `WorldToCell`, `GetPlayerCell`, `GetVisitedCells`, `GetModuleAt`, 시드. `SetEdge`는 경계를 바꾸고 `OnEdgeChanged`를 보낸다(금 간 벽 파괴용). **층:** `BuildDungeon`은 1층을 짓고, `RequestFloorChange(층)`이 다음 틱에 현재 층을 지우고 그 층을 짓는다(`OnFloorChanged`). `GetCurrentFloor`·`GetNumFloors`·`GetCurrentFloorRecord`·`FindFloorRecord`·`FindFloorLayout`·`MovePlayerToCell`. `GenerateLayout(정의, MapSeed, 층)`. **지도 기록:** `GetMapRecord`, `SurveyMark(칸)`(조사 완료 기록 → `OnMarkSurveyed`), `IsMarkSurveyed`, `WorldToGridPosition`(실수 격자 좌표), `FindMarkRow`. 기록과 `RunEnteredRooms`는 `BuildDungeon`·`BuildDungeonWithMap`·`ClearDungeon` 때 비운다. |
| `ADungeonModuleAct` | `Public/Level/DungeonModuleAct.h` | 칸 하나. 액터 위치 = 칸 중심, 바닥 윗면 높이. `BuildModule`이 바닥과 네 변의 벽을 만들고, 통로·금 간 벽 변은 가운데를 `PassageWidth`만큼 비운다. 금 간 벽 액터가 정의되지 않았으면 그 틈을 `CrackedWallColor` 벽으로 막는다. 메시·머티리얼·색·치수는 블루프린트 기본값. 역할별 바닥 색으로 입구(초록)·필수(파랑)·방(황토)·통로(회색)를 임시 구분한다(`FloorMaterial`·`WallMaterial`을 넣으면 그 머티리얼). `BuildModule` 끝에 `BuildProps`가 `Props`(`FDungeonModuleProp`)를 칸 좌표 난수로 놓는다(위 "외부 에셋 적용 2"). |
| `ADungeonGridAct` | `Public/Level/DungeonGridAct.h` | 던전 레벨에 하나 둔다. 미리보기는 `PreviewFloor` 층을 그린다. 액터 위치가 (0,0) 칸 중심. `BeginPlay`에서 `bUseExpeditionLaunch`가 켜져 있고 `UExpeditionSubsys::IsExpeditionActive()`면 출정 정보로(`CarriedMap`이 있으면 `BuildDungeonWithMap`, 없으면 `BuildDungeon(던전, 0, 0, 위치)`), 진행 중인 출정이 없으면 액터의 `Dungeon`·`MapSeedOverride`·`RunSeed`로 `UDungeonSubsys::BuildDungeon`을 부르고 플레이어를 입구로 옮긴다. **에디터 미리보기:** Details의 `Dungeon|Preview` 버튼 `PreviewDungeon`·`PreviewRandomSeed`·`ClearPreview`가 Play 없이 `UDungeonSubsys::GenerateLayout`·`SpawnLayoutModules`로 같은 지형을 그린다(적·발견물 제외). 미리보기 액터는 Transient·`DungeonPreview` 태그라 레벨에 저장되지 않고 `BeginPlay`에서 지운다. 미리보기가 떠 있으면 `MapSeedOverride`·`Dungeon` 변경과 액터 이동 때 다시 그린다(`bAutoRefreshPreview`). `PreviewInfo`에 MapSeed·지형 CRC를 보여 준다. |
| `UExpeditionDS` | `Public/Data/ExpeditionDS.h` | 출정·귀환·거점 프로젝트 설정(`Project Settings > Game > Expedition`, `DefaultGame.ini`의 `[/Script/RA.ExpeditionDS]`). `TownLevel`, `ExpeditionDungeons`, `StartingGold`, `MaxStoredMaps`를 노출한다. |
| `UExpeditionSubsys` | `Public/Subsystem/ExpeditionSubsys.h` | 게임 인스턴스 서브시스템. 거점 자산(`FTownState`: 골드·보관 지도 `FStoredMap[]`), 출정 정보(`FExpeditionLaunch`), 정산 대기(`FExpeditionResult`)를 소유한다. `StartNewExpedition`·`StartExpeditionWithStoredMap`(보관함에서 제거 후 출정) → `FinishExpedition`(임시 룬 `ClearRunTempRunes`, 생존 시 `PendingResult` 기록, 사망 시 지도 소실, `TownLevel` 이동) → `SellPendingMap`·`StorePendingMap`·`SellStoredMap`과 판매가 계산(`EvaluateMap`·`EvaluatePendingMap`·`EvaluateStoredMap`, `GetQuestReward`는 항상 0 — 의뢰 완료금은 귀환 즉시 지급). 상태 변경 시 `OnTownStateChanged` 브로드캐스트. 저장 연결용 `GetTownState`·`SetTownState`. 장비(M2-2, 본문 T023): 새 게임 초기화 때 `UEquipmentDS` 시작 장비·룬 지급(무효 Guid는 새로) + 첫 무기·방어구 장착, `EquipWeapon`·`EquipArmor`(무효 Guid = 벗기)·`SetWeaponRune`(칸은 등급 `PermanentSlots`까지, 기존 룬은 `OwnedRunes`로 되돌림)·`GetEquippedWeapon`·`GetEquippedArmor`, 출정·정산 대기 중에는 거절. 출정할 때 장착 장비 사본을 `ActiveLaunch.Weapon`·`Armor`에 넣는다. 정산(M2-6, 본문 T030): `FinishExpedition`이 `SettleReturn`(배낭·주머니·퀵슬롯 → 창고, 임시 룬 해금률) 또는 `SettleRescue`(주머니만 보존, 무기·방어구 등급 소실 판정, `EnsureWeaponAfterLoss`)를 하고 결과를 `LastReport`(`HasLastReport`·`GetLastReport`·`ClearLastReport`)에 둔다. 저장 복원 `RestoreSavedState`. |
| `ADungeonReturnAct` | `Public/Level/DungeonReturnAct.h` | 1층 입구 귀환 지점(`IInteractIntf`). `UDungeonSubsys::SpawnLayoutModules`가 1층(`FloorIndex == 0`) 입구 칸 중심 + `ReturnOffset`에 스폰한다(클래스는 `UDungeonDefinitionDA::ReturnClass`, 비면 기본 클래스). 살아 있는 폰(`State.Dead` 없음)이 `InteractSphere` 안에서 E → `OnReturnRequested`(BP 연출) → `UExpeditionSubsys::FinishExpedition(폰, true)`. 기본 모습은 충돌 없는 노란 색 판(`ReturnColor`). |
| `ADungeonDoorAct` | `Public/Level/DungeonDoorAct.h` | 전투 잠금 문(2026-11-30). `UDungeonSubsys`가 잠근 칸의 통로 변 중앙에 스폰하고 `InitializeDoor(칸, 방향)`. 엔진 큐브를 `DoorSize`(두께·폭·높이)로 늘린 BlockAllDynamic 벽, 색 `DoorColor`. ASC가 없어 공격 대상이 아니다. `OpenDoor` → `OnDoorOpened`(BP) → 제거. |
| `AWorldLabelAct` | `Public/Level/WorldLabelAct.h` | 맵에 세우는 글자 하나(2026-12-13). 화면 공간 `LabelWidget`(Widget Class = `WBP_World_Label`)에 BeginPlay 때 `Label`을 넣는다. 거점 훈련장 이름표. |
| `ATownNPCAct` | `Public/Level/TownNPCAct.h` | 거점에 세워 두는 NPC(2026-12-13). 숨긴 마네킹 `BodyMesh`가 BeginPlay에 `IdleAnimation`을 반복 재생하고, `AppearanceMesh`(`URetargetMeshComp`, 플레이어와 같은 `BoneMap`)가 그 포즈로 다른 스켈레톤 메시를 보인다. 충돌·상호작용 없음(상점 화면은 옆 시설 액터가 연다). |
| `ATownPC` | `Public/Framework/TownPC.h` | 거점 레벨 컨트롤러(폰 없음). `BeginPlay`에서 `TownScreenClass`(`WBP_Town_Screen`) 위젯을 생성해 뷰포트에 올리고, 마우스 커서를 보이게 한 뒤 입력 모드를 `FInputModeUIOnly`(포커스 = 거점 화면)로 둔다. |
| `UTownScreenWdgt` | `Public/Widget/TownScreenWdgt.h` | 거점 화면(`WBP_Town_Screen`, `UExpeditionSubsys`만 읽고 호출). 미리 만든 `BindWidget` 위젯 트리(`GoldText`·`PendingSection`·`PendingText`·`SellPendingButton`·`StorePendingButton`·`StorageFullNotice`·`StoredMapList`·`EmptyStorageNotice`·`DepartList`)를 `OnTownStateChanged`에서만 `Refresh`한다. `NativeConstruct`에서 버튼과 서브시스템 이벤트를 구독하고 출정 항목(`BuildDepartEntries`)을 한 번 생성하며, `NativeDestruct`에서 구독을 해제한다. 보관 지도 항목(`StoredMapEntryClass`)은 개수 변화에 맞춰 재사용한다. |
| `UTownStoredMapEntryWdgt` | `Public/Widget/TownStoredMapEntryWdgt.h` | 거점 화면의 보관 지도 한 장 항목(`WBP_Town_StoredMapEntry`). `SetStoredMap`으로 `MapId`·`InfoText`·`DepartButton` 활성 상태를 갱신하고, `DepartButton`·`SellButton` 클릭 시 `UExpeditionSubsys::StartExpeditionWithStoredMap`·`SellStoredMap`을 호출한다. |
| `UTownDepartEntryWdgt` | `Public/Widget/TownDepartEntryWdgt.h` | 거점 화면의 새 지도로 출정 항목(`WBP_Town_DepartEntry`). `SetDungeon`·`SetCanDepart`로 `LabelText`(가격 `{Cost}` = `GetNewMapPrice`, 무료면 `FreeText`)와 `DepartButton` 활성 상태(출정 가능 + 골드 충분)를 설정하고, 클릭 시 `UExpeditionSubsys::StartNewExpedition`을 호출한다. |
| `ARuneEffectAct` | `Public/Rune/RuneEffectAct.h` | 룬 효과 액터 기반(M2-1, 본문 T010). `SpawnRuneEffect`(지연 스폰 → `InitializeRuneEffect(FRuneEffectContext)` → 완료, 같은 주인·클래스 수 `MaxInstancesPerSource` 초과 시 오래된 것 제거). `FRuneEffectContext`: 주인 ASC, 룬, 중첩, 대상, 이벤트 크기, SetByCaller 수치, 연쇄 깊이, 이미 맞은 대상. `IsValidEffectTarget`(ASC 있음, 주인 아님, 죽지 않음, `TargetTagRequirements`), `ApplyEffectToTarget`(레벨 = 중첩), `GetValueAtStack`, `EffectLifeSpan`. BP 연출 이벤트 `OnRuneEffectStarted`·`OnRuneEffectApplied`. 룬 훅을 보내지 않는다. |
| `ARuneBurstAct` | `Public/Rune/RuneBurstAct.h` | 한 번 터지는 범위. 반경 `Radius`, 부채꼴 반각 `ConeHalfAngle`(0 = 원), 최대 대상 `MaxTargets` 안의 대상에 `Effect` 적용 후 `DestroyDelay` 뒤 제거. 충격파·방어막 파괴 피해·화염 폭발. |
| `ARuneFieldAct` | `Public/Rune/RuneFieldAct.h` | 장판. 반경 `Radius`·지속 `EffectLifeSpan`(레벨 = 중첩) 동안 `PulseInterval`마다 범위 안 대상에 `Effect`. `OnFieldSized`로 BP 연출 크기를 맞춘다. |
| `ARuneKnockbackAct` | `Public/Rune/RuneKnockbackAct.h` | 대상 캐릭터를 정면 방향으로 `Distance`/`Duration`만큼 sweep 이동(`Status.Knockback`). 다른 적에 막히면 `PawnHitEffect`를 둘에 주고 깊이 < `MaxChainDepth`면 부딪힌 적에 넉백을 이어 놓는다. 벽에 막히면 `WallHitEffect` × `WallHitDamageMultiplier`. |
| `ARuneChainAct` | `Public/Rune/RuneChainAct.h` | 시작 대상 주변 `Radius` 안의 대상 `MaxTargets`명에게 `LinkInterval` 간격으로 `Effect`를 잇는다(`bHopFromLastTarget`면 사슬). `OnChainLink`로 BP 연출. |
| `URuneFollowUpGA` | `Public/GAS/Ability/RuneFollowUpGA.h` | 룬 후속 효과 어빌리티(본문 T009). `FRuneStackLevel::GrantedAbilities`로 주인에게 주어지고 BP의 `AbilityTriggers`로 발동한다. `Delay`(대기, `DelayResetEventTags`로 재시작) → `SelfEffect` 적용 / `SpawnEffectActor` 놓기(SetByCaller × 트리거 크기). 발동 횟수 `MaxActivations`는 `ActivationResetEventTags`로 초기화. |
| `URuneChoicePoolDA` | `Public/Data/RuneChoicePoolDA.h` | 3지선다 후보 풀(본문 T011). `Entries`(룬·비중), `ChoiceCount`(3), `bExcludeMaxStacked`. `DrawChoices`는 비복원 가중 추첨(`ExcludeRunes`로 지금 후보를 뺄 수 있다). |
| `URuneChoiceSubsys` | `Public/Subsystem/RuneChoiceSubsys.h` | 3지선다 진행(본문 T011). `RequestRuneChoice(폰, 풀, Source)`·`RequestCombatRewardChoice`(M2-4 진입점)·`ConfirmRuneChoice`(→ `AddRunTempRune`)·`RerollRuneChoice`(전체 리롤, 월드당 `RuneChoiceRerolls`회)·`GetRerollsRemaining`·`GetRerollsMax`, `OnRuneChoiceRequested`·`OnRuneChoiceResolved`. 추첨 난수열은 `RunSeed`로 초기화. 한 번에 하나만. |
| `ARuneShrineAct` | `Public/Level/RuneShrineAct.h` | 룬 성소 발견물(`IInteractIntf`, 본문 T011). E → 풀(`OverridePool` 또는 던전 정의 `RuneChoicePool`)로 3지선다 요청 → 고르면 사용 처리(`UsedColor`, `OnShrineUsed`). |
| `URuneChoiceWdgt` | `Public/Widget/RuneChoiceWdgt.h` | 3지선다 화면(`WBP_Rune_Choice`, 본문 T011). `BindWidget` `ChoiceContainer`, 선택 `RerollButton`·`RerollCountValue`(n)·`RerollMaxValue`(m). `SetRequest`가 후보 수만큼 `EntryWidgetClass` 항목을 맞추고 n/m을 채운다. 새로고침 클릭 → `RerollRuneChoice` 성공 시 `SetRequest` 다시. 문구는 WBP. 소켓 교체(M2-2, 본문 T024): 항목 클릭 → `SelectChoice` → `ConfirmRuneChoice`가 성공하면 끝(소켓이 남아 있으면 예전과 같다), 실패하고 `IsTempSocketFull`이면 `ReplacePanel`을 열어 임시 룬만 `ReplaceSlotClass` 칸으로 보여 준다(교체 중에는 후보·새로고침 비활성). 칸 클릭 → `ConfirmRuneChoiceReplacing`, 뒤로 → 후보 고르기, 취소 → `CancelRuneChoice`(성소는 남는다). |
| `URuneChoiceEntryWdgt` | `Public/Widget/RuneChoiceEntryWdgt.h` | 후보 하나(`WBP_Rune_ChoiceEntry`). `SelectButton`(필수), `Icon`·`NameText`·`StackText`(`StackFormat`)·`DescriptionText`(다음 중첩 설명). 클릭 → 부모 화면(`SetChoiceOwner`)이 있으면 `URuneChoiceWdgt::SelectChoice(Index)`, 없으면 예전처럼 `ConfirmRuneChoice(Index)`. `SetSelectable`로 버튼 활성. |
| `URuneSocketSlotWdgt` | `Public/Widget/RuneSocketSlotWdgt.h` | 룬 소켓 한 칸(`WBP_Rune_SocketSlot`, 본문 T024). `SetSocket(번호, 상태 Empty/Permanent/Temporary/Owned, 룬)` → 아이콘·이름, 상태 표지(`PermanentMark`·`TemporaryMark`·`EmptyMark`) 중 하나만 보이기. `SetClickable`(SlotButton 활성)·`SetSelected`(`SelectedFrame`), 클릭 → `OnSocketClicked(번호)`. 던전 소켓 표시·교체 패널·거점 장착 화면이 같이 쓴다. |
| `UWeaponSocketWdgt` | `Public/Widget/WeaponSocketWdgt.h` | 던전 Tab 화면의 무기 소켓 표시(`WBP_Weapon_Sockets`, 본문 T024). 폰의 `UEquipmentComp::OnEquipmentChanged`·`URuneCombatComp::OnRuneStacksChanged`에서만 `Refresh`: 무기 이름(장착 무기 정의)·등급 이름과 색(`UEquipmentDS::FindGrade`), 칸 = 영구 → 임시 → 빈 칸(총 = `GetMaxSockets`, 제한 없음이면 낀 수만큼), 칸은 다시 쓰고 클릭 불가. 폰이 없으면 `PreviewSocketCount` 빈 칸. |
| `UTownEquipWdgt` | `Public/Widget/TownEquipWdgt.h` | 거점 장착 화면(`WBP_Town_Equip`, 본문 T024). `OnTownStateChanged`에서 `Refresh`: 보유 무기 목록(장착·선택 표시), 방어구 목록(맨 앞 "방어구 없음"), 선택 무기의 영구 칸(`PermanentSlots`, 고른 빈 칸 강조), 보유 룬. 끼운 칸 클릭 = 빼기(`SetWeaponRune(무기, 칸, 무효)`), 빈 칸 클릭 = 고르기, 보유 룬 클릭 = 고른 빈 칸(없으면 첫 빈 칸)에 끼우기. 출정·정산 대기 중에는 모두 비활성. |
| `UTownEquipEntryWdgt` | `Public/Widget/TownEquipEntryWdgt.h` | 거점 무기·방어구 한 줄(`WBP_Town_EquipEntry`, 본문 T024). `SetWeapon`·`SetArmor`(정의 이름·아이콘, 등급 이름·색, 장착 표시, 선택 테두리; 무효 방어구는 `UnarmoredText`). `EquipButton` → `EquipWeapon`/`EquipArmor`, `SelectButton` → `OnEntrySelected`(무기만). |
| `UEquipmentComp` | `Public/Component/EquipmentComp.h` | 던전의 무기·방어구 적용(`APlayerChar` 기본 서브오브젝트, 본문 T023). `BeginPlay`: 출정 중이면 `FExpeditionLaunch::Weapon`·`Armor`, 아니면 `bApplyTestLoadout`일 때만 `TestWeapon`·`TestArmor`로 `ApplyLoadout`, 둘 다 아니면 아무것도 안 한다(이전 테스트 레벨 호환). `ApplyLoadout`: 이전 방어구 효과 제거 → 무기 정의 `SetEquippedWeapon` → 영구 룬 `SetBaseRunes` → `SetTempRuneCapacity(max(0, MaxSockets − 영구 룬 수))` → 방어구 `FindGradeEffect` GE(레벨 = 등급 번호)·루스 태그·`SetSlotBonus` → `OnEquipmentChanged`. `EndPlay`에 방어구 효과 제거. `GetMaxSockets`(무기 없으면 −1). 로그 `[Equipment]`. |
| `UArmorDefinitionDA` | `Public/Data/ArmorDefinitionDA.h` | 방어구 계열 하나(에셋 타입 `Armor`, `DA_Armor_<계열>`). `DisplayName`·`Icon`·`GradeEffects`(`FArmorGradeEffect`). `FindGradeEffect`(같은 등급, 없으면 낮은 등급 중 최고), `Resolve(ArmorId)`(에셋 매니저 → 동기 로드, 없으면 경고). |
| `UEquipmentDS` | `Public/Data/EquipmentDS.h` | 장비 설정(프로젝트 설정 > Game > Equipment). `GradeTable`, `StartingWeapons`·`StartingArmors`·`StartingRunes`. 개발용 `bGrantTestEquipment` + `TestWeapons`·`TestArmors`·`TestRunes`(Shipping 제외, 새 게임 때 시작 장비 뒤에 더함). `FindGrade(등급, Out)`: 행 이름 = 등급 enum 이름, 없으면 false·기본값·경고. |
| `UTownSubsys` | `Public/Subsystem/TownSubsys.h` | 거점 경제(M2-3, 본문 T026). 방어구 교체로 준비 칸 한도가 줄면 넘친 칸을 보관함으로 되돌린다(`HandleTownStateChanged`), 개발용 시험 아이템은 `Initialize`에서 `AddTownItems`. 상태는 `UExpeditionSubsys`의 `FTownState`. 보관함 `AddTownItems`(제작서 → 제작식 해금)·`RemoveTownItem`·`GetTownItemCount`, 해금 `IsRecipeUnlocked`·`UnlockRecipe`·`IsRuneUnlocked`·`UnlockRune`, 대장간 `GetVisibleRecipes`·`GetCraftBlockReason`·`Craft`, 상점 `GetShopSpent`·`BuyItem`(누적 지출 증가)·`SellItem`·`Get*SellPrice`·`SellWeapon`·`SellArmor`·`SellRune`, 거점 인벤토리(M3-4) `GetCarriedCapacity`·`GetCarriedInventory`·`EnsureCarriedInventory`·`MoveStorageToCarried`·`MoveCarriedToStorage`·`SetCarriedInventory`·`KeepUsableItemsInCarried`(`GetLoadoutCapacity`·`PrepareLoadoutItem`·`UnprepareLoadoutSlot`는 배낭 구역 래퍼). 바꾸는 함수는 `CanUseTown`일 때만, 끝에 `NotifyTownStateChanged`. 로그 `LogTown`. 룬 해금률(M2-6, 본문 T030): `GetRuneUnlockProgress`·`GetRuneProgressPerReturn`·`AddRuneUnlockProgress`(룬 ID 목록, 개수만큼 누적, 1이면 `UnlockRune`). |
| `URecipeDefinitionDA` | `Public/Data/RecipeDefinitionDA.h` | 제작식(M2-3, 에셋 타입 `Recipe`). `OutputType`(Weapon·Armor·Rune)·`OutputId`·`OutputGrade`·`GoldCost`·`Materials`·`bUnlockedByDefault`·`SortOrder`. `Resolve`·`GetAllRecipeIds`·`FindRecipeForOutput`(판매가용)·`GetCraftValue`(골드 + 재료 구매가)·`GetDisplayNameSafe`·`GetIconSafe`(비면 결과 정의 것). |
| `UShopDefinitionDA` | `Public/Data/ShopDefinitionDA.h` | 상점(M2-3, 에셋 타입 `Shop`). `Entries`(`FShopEntry`: 아이템 ID·`RequiredSpent`), `bBuysItems`·`bBuysEquipment`, `GetNextUnlockSpent`. 거점 상점 시설의 `FacilityData`. |
| `UTownDS` | `Public/Data/TownDS.h` | 거점 경제 설정(프로젝트 설정 > Game > Town). `EquipmentSellRatio`(0.45)·`LoadoutBaseSlots`(6)·`StartingUnlockedRunes`(파쇄)·개발용 `bGrantTestItems`/`TestTownItems`. 새 게임 초기화는 `UExpeditionSubsys::Initialize`. |
| `ATownFacilityAct` | `Public/Level/TownFacilityAct.h` | 거점 시설(M2-3). `FacilityName`·`ScreenClass`·`FacilityData`, `InteractSphere`(250). E → `ARAPC::OpenFacilityScreen(this)` → BP `OnFacilityOpened`. 기본 모습 엔진 원기둥(폰을 막음). |
| `UTownFacilityWdgt` | `Public/Widget/TownFacilityWdgt.h` | 시설 화면 기반(M2-3). `SetFacility` → `TitleText` = 시설 이름 → `OnFacilitySet` → `RefreshFacility`. `OnTownStateChanged`마다 `RefreshFacility`. `CloseButton`/`RequestClose` → `OnCloseRequested` → `ARAPC::CloseFacilityScreen`. 파생은 `OnFacilitySet`·`RefreshFacility`만 덮어쓴다. |
| `UTownHUDWdgt` | `Public/Widget/TownHUDWdgt.h` | 거점 맵 HUD(`WBP_Town_HUD`, 본문 T027). 골드, 정산 대기 지도(판매·보관, 보관함 가득 안내). 거점 PC BP의 `HUDWidgetClasses`. |
| `UTownStorageWdgt` | `Public/Widget/TownStorageWdgt.h` | 창고 5탭(`WBP_Town_Storage`, 본문 T027). 탭 버튼 → `TabSwitcher`. 탭 내용은 스스로 갱신하는 자식 위젯(위 "거점 경제" 결정 표). |
| `UTownStorageRuneWdgt` | `Public/Widget/TownStorageRuneWdgt.h` | 창고 룬 탭(본문 T027). 보유 영구 룬·해금된 룬을 `URuneSocketSlotWdgt` 칸으로 보기만. |
| `UTownItemGridWdgt` · `UTownItemEntryWdgt` | `Public/Widget/TownItemGridWdgt.h` | 거점 아이템 목록(본문 T027). 인스턴스 설정 `Source`(보관함/준비 칸)·`Action`(없음·판매·챙기기·빼기)·`CategoryFilter`. 상점 판매가 쓴다. 작은 탭 버튼 `AddTabButton`(M3-4). |
| `UTownStorageSlotsWdgt` | `Public/Widget/TownStorageSlotsWdgt.h` | 창고 보관함을 배낭과 같은 칸으로(M3-4, `WBP_Town_StorageSlots`). 분류 탭, 칸 클릭 = 선택·설명, [인벤토리로], 끌어 놓기(배낭 칸 → 이 위젯 = 창고로). `OnTownStateChanged`에서만 갱신. |
| `UTownStoredMapListWdgt` | `Public/Widget/TownStoredMapListWdgt.h` | 보관 지도 목록(본문 T027). 항목은 기존 `UTownStoredMapEntryWdgt`. 창고 지도 탭·출정 화면. |
| `UTownDepartWdgt` | `Public/Widget/TownDepartWdgt.h` | 출정 화면(본문 T027). 새 지도 출정 항목(`UTownDepartEntryWdgt`), 준비 칸 수/최대, 정산 대기 안내. 자식으로 보관 지도 목록·준비 칸·보관함 소비템 목록. |
| `UTownShopWdgt` · `UTownShopEntryWdgt` · `UTownSellEntryWdgt` | `Public/Widget/TownShopWdgt.h` | 상점(본문 T028). 구매 페이지(진열·잠금 조건·누적 지출·다음 해금), 판매 페이지(장비·룬 줄 + 보관함 아이템 `ItemSellGrid`). |
| `UTownForgeWdgt` · `UTownRecipeEntryWdgt` | `Public/Widget/TownForgeWdgt.h` | 대장간(본문 T028). 보이는 제작식마다 비용·재료 보유/필요·막힌 이유·결과물 보유 수(`OwnedText` "보유 {Count}", `UTownSubsys::GetOwnedCraftOutputCount`: 같은 ID·등급 장비, 룬은 보유 + 무기에 낀 것, M2-7 사용자 요청) → `Craft`, BP `OnCrafted`. |
| `USaveSubsys` | `Public/Subsystem/SaveSubsys.h` | 자동 저장·불러오기(M2-6, 본문 T030). 시작할 때 슬롯이 있으면 `URASG`를 읽어 `UExpeditionSubsys::RestoreSavedState`, 없으면 새 게임 상태 저장. 출정 중이 아닐 때 `OnTownStateChanged`마다 상태를 복사해 다음 틱에 한 번 쓴다. `IsSaveEnabled`(PIE는 `bUseSaveInEditor`), `SaveNow`, `DeleteSave`, 콘솔 `RA.SaveDelete`·`RA.SaveNow`. 로그 `LogSave`. |
| `UQuestDefinitionDA` | `Public/Data/QuestDefinitionDA.h` | 길드 의뢰 하나(M3-1, 에셋 타입 `Quest`). 던전·선행 의뢰·조건(`RequiredMarks`·`RequiredKills`)·보상(`RewardGold`·`RewardItems`·`RewardRunes`·`RewardDescription`)·완료 화면 문구. `Resolve`·`GetAllQuestIds`(SortOrder). |
| `UQuestSubsys` | `Public/Subsystem/QuestSubsys.h` | 의뢰 진행(M3-1). `IsQuestCompleted`·`IsQuestActive`·`GetVisibleQuests`·`GetActiveQuestsForDungeon`·`GetConditionStates(의뢰, 월드)`·`AreConditionsMet`·`CompleteQuestsOnReturn`(무사 귀환 때 완료·보상, `FinishExpedition`이 부름)·`FindCompletionQuest`. 로그 `LogQuest`. |
| `UEnemyHazardGA` | `Public/GAS/Ability/EnemyHazardGA.h` | 바닥 장판 공격(M3-1, 본문 T033). 준비 → 목표 자리(최대 `CastRange`)에 `HazardClass` n개(`HazardCount`, `HazardScatterRadius`) → 회복. 경로 표시 = 첫 장판 정사각형. 동시 장판 `MaxActiveHazards`. |
| `UEnemySummonGA` | `Public/GAS/Ability/EnemySummonGA.h` | 적 소환 공격(M3-1, 2026-12-02 사용자 요청, Claude 구현). `SummonEntries`·`SummonCount`·`MaxAliveSummons`·`SummonRadius`·`bSummonsDropLoot`, BP 이벤트 `OnSummoned`. 경로 표시 없음. 체력 조건은 `PatternMaxHealthRatio`. |
| `AEnemyHazardAct` | `Public/Enemy/EnemyHazardAct.h` | 바닥 장판(M3-1, 본문 T033). 반지름 `Radius`·수명 `LifeSpan`·주기 `PulseInterval`마다 겹친 유효 대상(`RACombat::IsValidAttackTarget`)에 GA가 넘긴 효과를 주인 ASC로 건다. BP 이벤트 `OnHazardStarted`·`OnHazardApplied`. |
| `UTownQuestBoardWdgt` · `UTownQuestEntryWdgt` | `Public/Widget/TownQuestBoardWdgt.h` | 출정 게시판 의뢰 목록·한 줄(M3-1, 본문 T034). `OnTownStateChanged`에서 갱신, 조건·보상·완료 표시. |
| `UQuestTrackerWdgt` | `Public/Widget/QuestTrackerWdgt.h` | 던전 의뢰 진행(M3-1, 본문 T034, Tab 지도 화면 안). 지형 생성·층 이동·표식 조사·적 처치 이벤트에서 갱신. |
| `UBossHealthBarWdgt` | `Public/Widget/BossHealthBarWdgt.h` | 화면 위 보스 체력 바(M3-1, 본문 T034). `UEnemyEncounterSubsys::OnBossChanged` + 보스 ASC 체력 변경 델리게이트. |
| `UQuestCompleteWdgt` | `Public/Widget/QuestCompleteWdgt.h` | 결과창 뒤 의뢰 완료 화면(M3-1, 본문 T034). `ARAPC::CloseReportScreen`이 `UQuestSubsys::FindCompletionQuest`로 연다. |
| `FImpactFeedback` · `UFeedbackSubsys` | `Public/Data/FeedbackData.h` · `Public/Subsystem/FeedbackSubsys.h` | 타격·시각 피드백 한 묶음과 재생(M3-2, 본문 T036). `Play(컨텍스트, 묶음, 위치, 회전)`: 나이아가라 스폰(반복 시스템이면 `LoopingEffectDuration` 뒤 끔) → 소리 → 셰이크(옵션이 켜져 있고 거리 안일 때 첫 로컬 PC 카메라). 칸 목록은 "타격 피드백·조작 안내·연출" 결정. |
| `UGameOptionSubsys` | `Public/Subsystem/GameOptionSubsys.h` | 플레이어 옵션(M3-2). `IsCameraShakeEnabled`·`SetCameraShakeEnabled`·`GetCameraShakeScale`·`SetCameraShakeScale`·`GetMouseSensitivityScale`·`SetMouseSensitivityScale`(12-03, `MouseSensitivityMin`~`Max`), 바뀌면 `SaveConfig` + `OnGameOptionsChanged`. |
| `URadarWdgt` | `Public/Widget/RadarWdgt.h` | 좌측 상단 레이더(2026-12-03). 매 프레임 NativePaint: 배경 원·거리 링·시야 선 → 대상 점(`TrackedTags`, `IgnoredTags`, 보스 색·크기, 범위 밖은 가장자리) → 캐릭터 방향 화살표. 위쪽 = 소유 PC 컨트롤러 Yaw. 마우스를 받지 않는다. |
| `APlayerChar` | `Public/Player/PlayerChar.h` | 플레이어 캐릭터. 3인칭 카메라 붐(컨트롤러 회전, 벽에 닿으면 당김)·카메라, 룬·배낭·장비 컴포넌트, 타격 줌 `PlayImpactZoom`, 구출 사망 `HandleDeath`. 이동 방향을 보고 `State.AimLocked` 동안은 돌지 않는다(`HandleAimLockedChanged`). 무기 메시 `WeaponStaticMesh`·`WeaponSkeletalMesh`를 `RefreshWeaponVisual`이 장착 무기 데이터로 붙인다(소켓 기본 `DefaultWeaponSocket`, 2026-12-11). |
| `URetargetMeshComp` | `Public/Component/RetargetMeshComp.h` | 겉모습 메시(2026-12-12). 부모 스켈레탈 메시(리더)의 포즈를 스켈레톤이 다른 이 메시로 옮긴다. 메시가 있으면 처음 필요할 때 초기화: 뼈 짝(`BoneMap`, 같은 이름), 두 기준 자세 컴포넌트 공간, 키 비율 → 애님 클래스 `URetargetPoseAnimInst`, 리더 틱 다음, 리더 숨김(`bHideLeaderMesh`)·LOD 0. `GetRetargetedAttach`(리더 소켓 → 이 메시 뼈 + 보정 오프셋). 로그 `[Retarget]`. |
| `URetargetPoseAnimInst` | `Public/Animation/RetargetPoseAnimInst.h` | 애님 BP 없는 네이티브 애님(2026-12-12). 프록시가 게임 스레드에서 리더 컴포넌트 공간 뼈를 복사하고, 작업 스레드에서 회전 차이를 기준 자세에 얹어 로컬 포즈를 만든다. |
| `UCinematicSubsys` | `Public/Subsystem/CinematicSubsys.h` | 전투 중 연출(M3-2, Claude 구현). `PlayEnemyCinematic(적, FEnemyHealthCinematic)` → 정지(`State.Cinematic`·`State.Invincible`, `OnCinematicStateChanged(true)`) → 칸 가운데 도약 → 포효·`LS_` 시퀀스(`CreateLevelSequencePlayer`, `TransformOrigin`, `SetBindingByTag`, `ForceRestoreState`) → `StopCinematic`. `IsCinematicPlaying`. 로그 `LogCinematic`. |
| `UTutorialDefinitionDA` · `UTutorialSubsys` | `Public/Data/TutorialDefinitionDA.h` · `Public/Subsystem/TutorialSubsys.h` | 훈련장 튜토리얼(M3-2, 본문 T037). `StartTutorial`·`NotifyTutorialEvent`·`SkipTutorial`·`GetCurrentStep`·`GetCurrentProgress`, `OnTutorialChanged`·`OnTutorialFinished`, 끝나면 `FTownState::bTutorialCompleted` 저장. |
| `ATrainingZoneVol` | `Public/Level/TrainingZoneVol.h` | 거점 훈련장 볼륨(M3-2, 본문 T037). 겹치는 동안 전투·지도 입력 켜기, 새 게임이면 시작 지점으로 옮겨 튜토리얼 시작. |
| `UTutorialWdgt` · `USystemMenuWdgt` | `Public/Widget/TutorialWdgt.h` · `Public/Widget/SystemMenuWdgt.h` | 튜토리얼 안내 패널(진행 중일 때만, 건너뛰기)·Esc 시스템 메뉴(계속·조작 안내·셰이크 옵션·마우스 감도 슬라이더·종료 확인·튜토리얼 건너뛰기)(M3-2, 본문 T037). `ARAPC::OpenSystemMenu`·`CloseSystemMenu`. |
| `UTownMapGridWdgt` | `Public/Widget/TownMapGridWdgt.h` | 거점 간이 지도(M3-2). 시설·훈련장·플레이어를 매 프레임 그린다. 색·크기·여백·"훈련장" 문구는 WBP 기본값. |
| `UCombatHealthBarWdgt` | `Public/Widget/CombatHealthBarWdgt.h` | 체력 바(2026-12-03). `SetTarget(액터)` → 그 ASC의 Health·MaxHealth·Shield 변경에서만 `HealthBar`·`ShieldBar`(방어막 0이면 숨김)·`HealthText`(`HealthFormat`) 갱신. `NameText`(선택)는 `SetTarget` 때 대상이 `AEnemyChar`면 `GetEnemyDisplayName`(적 BP `DisplayName`, 2026-12-12 광산 5종에 한국어 이름), 아니면 숨김. `bFollowOwningPawn`(HUD: 소유 폰이 바뀌면 다시 묶음), `bHideWhenDead`(적). |
| `UDamageNumberWdgt` | `Public/Widget/DamageNumberWdgt.h` | 피해 숫자 하나(2026-12-03). `Setup(월드 위치, 피해)` → 매 틱 화면 투영·위로 이동·끝에서 투명 → 스스로 제거. `ARAPC::ShowDamageNumber`(`DamageNumberClass`)가 만든다. |
| `ATrainingDummyChar` | `Public/Character/TrainingDummyChar.h` | 훈련장 허수아비(M3-2). 피해 이벤트 뒤 `RegenDelay`초에 `RegenRatio`만큼 회복. |
| `UObjectPoolSubsys` | `Public/Subsystem/ObjectPoolSubsys.h` | 던전 액터 오브젝트 풀(2026-12-13, 위 "던전 오브젝트 풀링과 로딩 화면"). `AcquireActor`·`Acquire<T>`·`ReleaseActor`·`ReleaseOrDestroy`(정적)·`Warmup`·`WarmupAsync`(프레임 예산으로 나눠 만들기)·`IsWarmupPending`·`IsWarmingUp`·`IsInPool`·`GetFreeCount`. 로그 `LogObjectPool`. |
| (풀과 월드 순회) | 월드를 `TActorIterator`로 도는 곳(레이더 대상·표식 탐지, 연출 정지, 개발용 측정)은 `UObjectPoolSubsys::IsPooledActor`로 풀에서 쉬는 액터를 건너뛴다(2026-12-13: 쉬는 적이 레이더 가장자리 점으로 보이던 문제). 새로 월드를 순회하는 코드도 같이 건너뛴다. | |
| `IPoolableIntf` | `Public/Interface/PoolableIntf.h` | 풀에서 다시 쓰는 액터. `OnPoolWarmup`(웜업으로 만든 직후)·`OnPoolAcquired`(꺼낸 뒤)·`OnPoolReleased`(넣기 전), 모두 BlueprintNativeEvent. 구현: `ADungeonModuleAct`·`ADungeonDoorAct`·`ADungeonStairsAct`·`ADungeonReturnAct`·`ADungeonMarkAct`·`ARuneShrineAct`·`ACrackedWallAct`·`AEnemyChar`. |
| `ULoadingScreenSubsys` | `Public/Subsystem/LoadingScreenSubsys.h` | 로딩 화면(2026-12-13). `BeginLoading(일)`·`IsInputBlocked`·`IsLoading`·`OnLoadingFinished`. 맵 로드는 `PreLoadMap`·`PostLoadMapWithWorld`로 알아챈다. 수치는 `UExpeditionDS`의 `Loading*`. 로그 `LogLoadingScreen`. |
| `UProfileRunSubsys` | `Public/Subsystem/ProfileRunSubsys.h` | 개발용 자동 측정(2026-12-13 사용자 요청). 콘솔 `RA.ProfileRun`이 입력 없이 출정 → 점광원 끄고 켜기 → 전투 칸 3곳(`UDungeonSubsys::GetNextPendingCombatCell` → `MovePlayerToCell`, 체력 0으로 처치) → 층 이동 5번 → 보스 체력 45%(연출) → 귀환 → `csvprofile stop` → 종료를 실제 시간에 맞춰 돌리고 단계마다 `PR <단계>` 표시를 남긴다. 측정 표시 매크로는 `Framework/RAProfiling.h`(`RA_PROFILE_SCOPE`·`RA_PROFILE_MARK`). 귀환 정산이 저장되므로 측정용 패키지에서만 쓴다. |
| `URASG` | `Public/Save/RASG.h` | 저장 파일(M2-6). `SaveVersion`(현재 `CurrentVersion` 1), `TownState`, `PendingResult`. 로직 없음. |
| `FRuneUnlockRow` | `Public/Data/RuneUnlockRow.h` | 룬 해금률 한 줄(M2-6). 행 이름 = 룬 에셋 이름, `ProgressPerReturn`(귀환 때 낀 룬 하나당 증가량 0~1). `UTownDS::RuneUnlockTable`. |
| `UExpeditionReportWdgt` | `Public/Widget/ExpeditionReportWdgt.h` | 정산 결과창(M2-6, 본문 T031, `WBP_Town_Report`). `ShowReport(FExpeditionReport)`: 생존/구출 패널, 회수·소실 아이템 목록(`UTownItemEntryWdgt` 재사용), 제작식 해금 수, 룬 해금률 줄, 지도 소실, 잃은 장비·영구 룬, 망치 지급 안내. 문구 형식은 `EditDefaultsOnly`, 라벨은 WBP. 닫기 → `OnCloseRequested` → `ARAPC::CloseReportScreen`. |

### GameplayTag

| 분류 | 태그 |
| :--- | :--- |
| 상태 | `State.Dead`, `State.Dodging`, `State.AimLocked`, `State.Shielded`, `State.StaggerResist`, `State.Staggered`, `State.Invincible`, `State.HitRecovery`(피격 후 역경직: 적 행동 정지), `State.Cinematic`(연출 중: 적 행동 정지, M3-2) |
| 튜토리얼 | `Tutorial.Move`, `Tutorial.Dodge`, `Tutorial.Interact`, `Tutorial.Map`, `Tutorial.QuickSlot` (ARAPC 입력 → `UTutorialSubsys::NotifyTutorialEvent`) |
| 상태이상 | `Status.Burn`, `Status.Stun`, `Status.Slow`, `Status.Knockback`, `Status.BloodCharge` |
| 진영 | `Team.Player`, `Team.Enemy` (`ACombatChar::DefaultOwnedTags`) |
| 능력치 이벤트 | `Event.Stat.Damaged`, `Event.Stat.ShieldBroken`, `Event.Stat.Overheal` (룬 최초 발동 훅이 아니다) |
| 어빌리티 | `Ability.Combo`, `Ability.Dodge`, `Ability.EnemyAttack`, `Ability.Item` |
| 쿨다운 | `Cooldown.Dodge` |
| 입력·콤보 이벤트 | `Event.Input.Attack`, `Event.Combo.Hit`, `Event.Combo.Next` |
| 피격 쪽 이벤트 | `Event.Hit.Finisher` (피니시 타에 맞은 액터에 보낸다. 룬 최초 발동 훅이 아니다) |
| 룬 최초 발동 훅 | `Event.Rune.BasicHit`, `Event.Rune.ComboFinisherHit`, `Event.Rune.RoomEnter`, `Event.Rune.EnemyKill` |
| 룬 식별 | `Rune`, `Rune.Break`, `Rune.Guard`, `Rune.Fire`, `Rune.Gust`, `Rune.Lightning`, `Rune.Vampire` (로직에서 특정 룬을 고르는 데 쓰지 않는다) |
| 효과 표지 | `Effect.CrackedWall.Break`, `Effect.Hit.NoReact`(피격 반응 없음, 지속 피해 GE 에셋), `Effect.Hit.Finisher`(피니시 피해 스펙의 동적 태그) |
| SetByCaller | `SetByCaller.Damage`, `SetByCaller.Magnitude`, `SetByCaller.DamageMultiplier`, `SetByCaller.Duration`, `SetByCaller.PushScale` |

### 능력치 초기화 테이블

`ACombatChar::InitStatsTable`에는 행 구조가 `AttributeMetaData`인 DataTable을 넣는다. 행 이름은 `StatAttrSet.<속성 이름>`이고, `BaseValue` 열에 초깃값을 적는다. (예: `StatAttrSet.MaxHealth`, `StatAttrSet.Health`) 테이블이 없거나 `MoveSpeed` 행이 없으면 이동 속도는 이동 컴포넌트 기본값을 쓴다.

### 알려진 제한

- 적 공격 경로 표시와 실제 공격 맞추기는 T041(2026-12-07, M3-4)에서 고쳤다(사용자 PIE 확인 전): 판정 기준 위치를 조준 고정 순간 위치(`UEnemyAttackGA::GetAttackOrigin`)로 두고, 돌진은 `RootMotionSource_MoveToForce`로 표시 끝 도착점까지 가서 거리로 끝내며, 근접·돌진·투사체 표시는 판정 구가 쓸고 지나가는 범위 그대로 그린다. 확인 로그: `aim locked`(표시 길이) ↔ `charge end`(달린 거리·멈춘 이유 distance/hit/wall/time)·`melee hit`·`projectile fired`(판정 범위·drift). 표시 시간(준비 − 뒷걸음 시간 + `PreAttackDelay`)이 0.2~0.25초로 짧은 적(벌레·박쥐·거미)은 그대로다(밸런스 결정).
- 적 BP에서 `PushDistance` > 0이면 `StaggerDuration` > 0 또는 `CancelAbilityTags` = `Ability.EnemyAttack`으로 둔다(밀림과 돌진 루트 모션이 동시에 걸리지 않게).
- 적: 층을 옮겼다 돌아와도 이번 출정에서 끝낸 전투 칸의 적은 다시 나오지 않는다(위 "전투 잠금" 층 이동). 전투 잠금을 끈 던전(`bLockCellsDuringCombat` = false)은 칸별 처치를 기록하지 않아 층을 옮기면 적이 다시 스폰된다.
- 적 수치는 적 BP의 `EnemyData` 행에 묶여 있다. 같은 적을 던전마다 다른 수치로 쓰려면 적 BP 자식을 하나 더 만든다(M3-3 확장성 테스트). `Enemy/*Stats.csv`(`DT_Enemy_*_Stats`)는 `EnemyData` 행이 없을 때만 쓰이는 옛 초기화 테이블이다(T039 확인).
- 귀환·구출 정산·저장(M2-6): 해금률은 결과창과 대장간 룬 제작식(막힌 이유 문구)에 보이고 창고 룬 탭에는 없다. 사망 순간 3지선다가 떠 있고 임시 소켓이 남아 있으면 기존 취소 규칙이 거절해 화면만 닫고, 남은 요청은 거점으로 레벨을 옮길 때 사라진다(T031). 사망 연출은 `APlayerChar::OnPlayerDied`(BP)에 아직 아무것도 없다. 타이틀 화면(새 게임/이어하기)은 없다.
- 무기 메시 `AttachOffset`은 망치·창 모두 0이다. 창은 2026-12-13 에디터 캡처(마네킹 `HandGrip_R` + `AS_Player_Spear_Thrust_Mid` 자세)로 확인했다: 오른손이 날 아래 자루를, 왼손이 자루 끝을 잡아 보정하지 않았다. 망치는 화면 확인 전. 창 타별 애니메이션의 판정·다음 타 시각은 눈대중 값이다. 겉모습 메시(`SK_CharM_Forge`)는 런타임 회전 옮기기라 손가락·어깨가 마네킹과 조금 다를 수 있고 무기는 보정 오프셋으로 붙는다(화면 확인 전).
- 외부 적 메시의 크기·방향(Yaw −90)·높이·캡슐·이동 애니메이션 기준 속도(`AnimSet.MoveAnimSpeed`)는 눈대중 값이다. 거미 메시는 공격·피격 시퀀스에 루트 모션이 없다. 슬라임·개미·Swarm08의 뼈 수평 이동은 루트 뼈 고정으로 막았다(다른 뼈가 움직이면 `AnimSet.LockedBones`에 이름을 더한다).
- `_ExternalAssets/Enemy`(Gruntling, 약 17MB)는 본편에서 쓰지 않고 테스트 028·031 레벨에 놓인 적만 참조한다. 머티리얼 인스턴스 2개(`CharM_Gruntling`·`_Avalanche`)에 남아 있던 없는 경로 `/Game/Effects/Textures/T_Dissolve_Mob_M` 참조는 2026-12-13 재저장으로 지웠다(파라미터 값은 그대로).
- 던전 장식의 수치(횃불 높이·빛 세기, 기둥 배율, 확률)는 눈대중 값이고 `BP_DungeonModuleAct_OldMine`의 `Props`에서 고친다. Megascans 기둥 텍스처가 4K라 저장소가 커진다(필요하면 텍스처 `MaxTextureSize`를 줄인다).
- 타격 피드백·조작 안내·연출(M3-2): 소리는 칸만 있고 에셋이 없다(사람이 `SW_`·`MS_`를 만들어 각 피드백 칸 `Sound`에 넣는다). 이펙트는 Niagara 템플릿 임시. 보스 포효 모션은 엔진 `MM_Attack_01` 임시, 시퀀스는 카메라만 있다(보스 애니메이션 트랙은 사람이 Sequencer에서 `Boss` 바인딩 태그를 단 포제서블로 추가할 수 있다). 훈련장 구역이 바닥에 표시되지 않는다(거점 Tab 지도에는 보인다). 보스 거미집 장판이 맵(격자) 바깥에 떨어질 때가 있다 — 2026-12-02 사용자 결정: 나중에 맵 바깥을 가리는 것으로 해결한다(코드 수정 없음).
- 보스·의뢰(M3-1): 보스는 `BT_Enemy_Chase`라 사거리(780, T039) 안에서 쓸 수 있는 패턴이 모두 쿨다운이면 제자리에서 기다린다(`UEnemyAttackBTT` `bWaitUntilReady`). T039에서 근접 거리 0~300·돌진 260~780·돌진 쿨 4초로 공백을 줄였다. 여전히 어색하면 보스 전용 BT(사용자가 손으로 만든다)가 필요하다. 보스 연출(메시·애니메이션)은 광산 거미 메시 확대·엔진 공격 모션 임시. README 7.3 1번 의뢰 보상의 "가죽/판금 일반 제작서"는 처음부터 해금이라 주지 않는다(T029·T035).
- 거점 경제(M2-3): 맵의 시설 이름은 3D 글자 대신 화면 공간 이름표(`WBP_World_Label`)로 한국어 표시(위 "상호작용 안내와 월드 이름표"). 희귀 제작서는 보스 드롭으로만 얻는다(M3-1). 개발용 콘솔 명령(Shipping 제외, 거점에서만) `RA.GiveTownItem <아이템 에셋 이름> [개수]`·`RA.GiveGold <골드>`(`UTownSubsys.cpp`). M1-4 거점 화면(`ATownPC`·`UTownScreenWdgt`)은 테스트 006~008에서만 쓴다.
- 장비(M2-2): 시험 장비 지급(`UEquipmentDS::bGrantTestEquipment`)은 꺼져 있다. 던전만 볼 때는 테스트 015·020의 `bApplyTestLoadout`. 판금 전설 `Plate.BossShieldRatio`는 전설 등급이 MVP 밖이라 연결하지 않았다(위 "보스·의뢰"). 소켓 칸(76px)이 5칸 이상이면 배낭 화면 폭(320)을 넘는다(영웅·전설 무기, 필요하면 `SocketContainer`를 WrapBox로).
- README의 함정은 아직 없다(가죽 탐지·조명탄은 표식만 드러낸다). 가죽 탐지·물약 등급·조명탄 빛은 12-03에 구현했다(위 "탐지 반경·물약 등급·조명탄 빛").
