# T026 거점 경제 서브시스템 본문
- 마일스톤: M2-3
- 담당: Codex
- 브랜치: feat-town-economy-code (main에 `feat-m2-3-structure`가 머지된 뒤 그 위에서)
- 먼저 읽을 것: README.md 4.1·5장·6.1~6.3, Docs/Rules/Architecture.md "거점 경제: 걸어 다니는 거점 + 시설 상호작용"·"장비 인스턴스와 룬 소켓"

## 구조 (Claude가 미리 만든 파일)
- `RA/Source/RA/Public/Subsystem/TownSubsys.h` / `Private/Subsystem/TownSubsys.cpp` (Initialize·CanUseTown·GetTownItems·GetPreparedLoadout은 구현됨)
- `RA/Source/RA/Public/Data/RecipeDefinitionDA.h` / `Private/Data/RecipeDefinitionDA.cpp` (GetPrimaryAssetId는 구현됨)
- 참고(수정 금지): `Data/ExpeditionData.h`(`FTownState` 새 필드), `Data/ShopDefinitionDA.h`, `Data/TownDS.h`, `Subsystem/ExpeditionSubsys.h`(`GetMutableTownState`·`NotifyTownStateChanged`), `Data/ItemDefinitionDA.h`(`UnlockRecipes`), `Data/EquipmentDS.h`(`FindGrade`), `Data/ArmorDefinitionDA.h`(`Resolve`·`FindGradeEffect`)

## 할 일
헤더 주석의 "동작 계약"대로 `.cpp`의 `// ---- 아래 본문은 T026` 아래 함수 본문을 채운다. 선언·시그니처는 바꾸지 않는다.

1. `URecipeDefinitionDA`
   - `Resolve`: `UItemDefinitionDA::Resolve`와 같은 방식(에셋 매니저 `GetPrimaryAssetPath` → `TryLoad`/동기 로드 → Cast).
   - `GetAllRecipeIds`: `UAssetManager::GetPrimaryAssetIdList("Recipe")` → 각 정의의 `SortOrder` 오름차순, 같으면 ID 이름순.
   - `FindRecipeForOutput`: 모든 제작식 중 `OutputType`·`OutputId`가 같고(룬이 아니면 `OutputGrade`도 같은) 첫 번째.
   - `GetCraftValue`, `GetDisplayNameSafe`(결과 정의: `UWeaponDefinitionDA`·`UArmorDefinitionDA`·`URuneDefinitionDA`의 `DisplayName`, 무기 정의에 이름 필드가 없으면 에셋 이름), `GetIconSafe`.
2. `UTownSubsys` 나머지 전부. 공통 계약(헤더 클래스 주석): 바꾸는 함수는 `CanUseTown()`이 false면 실패(단 `AddTownItems`·`UnlockRecipe`·`UnlockRune`은 보지 않는다), 성공 시 `Expedition->NotifyTownStateChanged()` 한 번 + `UE_LOG(LogTown, Log, ...)` 한 줄, 개수·가격 1 이상만.
   - 상태는 `Expedition->GetMutableTownState()`로 직접 고친다.
   - 무기 정의·방어구 정의·룬 정의를 찾을 때는 각 클래스의 `Resolve` 또는 에셋 매니저 동기 로드(`UTownEquipWdgt.cpp`의 방식 참고).
   - `Craft`의 새 무기 `PermanentRunes`는 `UEquipmentDS::FindGrade(등급).PermanentSlots`칸의 무효 ID.
   - 판매가는 `FMath::FloorToInt(GetCraftValue() * GetDefault<UTownDS>()->EquipmentSellRatio)`.
   - `SellWeapon`: 낀 영구 룬(유효 ID)을 `OwnedRunes`로 돌린 뒤 무기를 지운다. 장착 무기·장착 방어구는 팔 수 없다.
   - `BuyItem`: 지불액만큼 `ShopSpent.FindOrAdd(Shop->GetPrimaryAssetId())` 증가 → `AddTownItems`(Notify는 전체에서 한 번만 되게 정리해도 된다).
   - `PrepareLoadoutItem`: 소비 분류(`EItemCategory::Consumable`)만. 한도는 헤더 주석대로.
3. 코드에 아이템·장비·상점·룬 이름을 쓰지 않는다.

## 수정 가능한 파일
- `RA/Source/RA/Private/Subsystem/TownSubsys.cpp`
- `RA/Source/RA/Private/Data/RecipeDefinitionDA.cpp`

## 데이터
- 새 데이터 없음. 수치는 `UTownDS`(프로젝트 설정 > Game > Town), 제작식·상점 DA, 아이템 DA에 있다(에셋은 Claude가 T029 수치로 만든다).

## 완료 기준
- [x] UE 5.8.4에서 Visual Studio 프로젝트 파일 재생성 성공 (AGENTS.md 6장)
- [x] `RAEditor Win64 Development` 빌드 성공
- [x] 수치가 하드코딩되지 않고 에디터에서 수정 가능
- [x] 코드 검토에서 거래·준비물 변경의 출정 중·정산 대기 중 거절 및 성공 시 `OnTownStateChanged` 단일 호출 확인. 보상 API 세 가지는 예외.
- [x] 코드 검토에서 `AddTownItems`의 잠긴 제작식 해금 및 묶음당 한 장 소비 확인.
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- Claude 통합 시 시험 레벨에서 제작서 지급을 `AddTownItems`에 연결한다. 에셋과 확인 절차는 아래 테스트 폴더 항목을 따른다.

## 완료 보고 (수행자가 작성)

- 변경한 파일
  - `RA/Source/RA/Private/Subsystem/TownSubsys.cpp`
  - `RA/Source/RA/Private/Data/RecipeDefinitionDA.cpp`
- 동작 설명
  1. 제작서가 `AddTownItems`로 들어오면 `UnlockRecipes` 중 잠긴 유효 제작식을 해금한다. 새 해금이 하나라도 있으면 묶음에서 한 장을 소비하고 나머지는 창고에 합친다. 기본 해금 제작식과 이미 해금한 제작식만 들어 있으면 전부 창고에 쌓인다.
  2. `GetVisibleRecipes`는 해금한 제작식을 `SortOrder`와 ID 이름순으로 보여 준다. `Craft`는 거점 상태, 제작식과 결과 룬 해금, 골드와 재료를 검사한 뒤 비용을 차감하고 장착 변경 없이 보유 목록에 결과를 추가한다. 새 무기는 등급의 `PermanentSlots` 수만큼 빈 영구 소켓을 갖는다.
  3. `BuyItem`은 상점의 누적 지출로 열린 물품을 창고에 넣고 골드와 해당 상점 지출을 갱신한다. 판매는 골드만 늘린다. 장착한 장비의 판매를 막고, 무기를 팔면 영구 룬을 돌려준다. 장비·룬 판매가는 제작가에 `EquipmentSellRatio`를 곱한 뒤 내림한다.
  4. `PrepareLoadoutItem`은 소비 아이템만 옮긴다. 기존 스택을 먼저 채우고 남은 칸을 쓰며, `MaxStack`·`MaxPerExpedition`·준비 칸 수를 적용한다. `UnprepareLoadoutSlot`은 수량을 창고로 되돌리고 빈 칸을 지운다.
  5. 거래와 준비물 변경은 출정 중·정산 대기 중 거절한다. 보상 지급용 `AddTownItems`·`UnlockRecipe`·`UnlockRune`은 그 상태에서도 호출할 수 있다. 실제 상태가 바뀐 호출은 `LogTown` 로그와 `OnTownStateChanged`를 각각 한 번 남긴다.
- 검증
  - Visual Studio 프로젝트 파일 재생성 성공. VS 2022의 .NET 10 C# 솔루션 지원 안내와 NarshaMCP 의존성 경고가 출력됐다.
  - `RAEditor Win64 Development` 빌드 성공. 두 변경 파일의 개별 컴파일과 RA 모듈 링크를 확인했다.
- 조정 위치
  - 프로젝트 설정 > Game > Town의 `EquipmentSellRatio`·`LoadoutBaseSlots`, 장착 방어구 DA의 `BackpackSlotBonus`, 장비 등급 테이블의 `PermanentSlots`.
  - 아이템 DA의 `BuyPrice`·`SellPrice`·`MaxStack`·`MaxPerExpedition`·`UnlockRecipes`, 상점 DA의 `Entries.RequiredSpent`·`bBuysItems`·`bBuysEquipment`, 제작식 DA의 `GoldCost`·`Materials`·`SortOrder`·`bUnlockedByDefault`.
- 테스트 폴더
  - Claude가 `Content/RA/Test/016_TownEconomy/`에 `Lvl_Test_TownEconomy`와 `GM_Test_TownEconomy`를 만들고, 거점 시설과 플레이어를 연결한다. 기존 거점 플레이어 에셋이 호환되면 재사용한다.
  - 테스트에서 잠긴 제작식, 이미 해금된 제작식, 제작서와 소비 아이템을 준비한다. `bGrantTestItems`는 창고 배열을 직접 초기화하므로, 제작서 소비 확인은 테스트에서 `AddTownItems`를 직접 호출해 진행한다.
  - 사용자 확인 순서. 같은 제작서 두 장을 지급하고 한 장만 남는지 본다. 상점에서 잠긴 품목을 선택한 뒤 열린 품목을 사서 해당 상점의 지출 기준을 채운다. 상점 판매로 지출이 늘지 않는지 확인한다. 대장간에서 제작한 무기의 빈 영구 소켓과 장착 상태를 확인하고, 영구 룬을 끼운 미장착 무기를 팔아 룬이 돌아오는지 본다. 출정 게시판에서 소비 아이템을 한도보다 많이 넣고, 준비 칸에서 빼 창고에 돌아오는지 확인한다. 각 성공 호출의 이벤트는 한 번, 실패 호출은 0회여야 한다.
- Architecture.md에 반영할 내용
  - 거점 경제 API 설명에 `AddTownItems`·`UnlockRecipe`·`UnlockRune`의 `CanUseTown` 예외와 T026 구현 완료를 반영한다.
  - `ItemDefinitionDA.h`의 부산물 자동 판매 주석은 README 6.2·6.3의 창고 보관 후 직접 판매 규칙과 다르다.
- 남은 문제
  - 시설 UI와 테스트 에셋은 M2-3 통합, 실제 귀환 보상 지급은 M2-6에서 연결한다.
  - 준비물을 채운 뒤 배낭 보너스가 작은 방어구로 바꾸면 기존 `EquipArmor`와 출정 경로는 준비물의 초과 칸을 조정하지 않는다. 던전에서 배낭 한도를 넘어가는 아이템의 처리는 통합 단계에서 확인이 필요하다.
