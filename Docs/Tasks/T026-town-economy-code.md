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
- [ ] 프로젝트 파일 재생성 성공, `RAEditor Win64 Development` 빌드 성공 (AGENTS.md 6장)
- [ ] 수치가 하드코딩되지 않고 에디터에서 수정 가능
- [ ] 바꾸는 함수가 출정 중·정산 대기 중에 실패하고, 성공 시 `OnTownStateChanged`가 한 번 온다
- [ ] 제작서 아이템이 `AddTownItems`로 들어오면 잠긴 제작식만 해금하고 한 장을 소비한다
- [ ] 테스트 폴더 `Content/RA/Test/016_TownEconomy` 동작 확인 — 사용자 확인 필요 (Claude가 통합하면서 만든다)

## 에디터에서 해야 할 일
- 없음(코드만). 확인용으로 필요한 에셋·절차가 떠오르면 여기에 적는다.

## 완료 보고 (수행자가 작성)
- 변경한 파일:
- 동작 설명:
- 테스트 폴더:
- Architecture.md에 반영할 내용:
- 남은 문제:
