# GenerateRules

새 C++ 클래스, 에셋, 폴더를 만들 때 따르는 규칙이다.
이전 프로젝트(ProjectSR, EclipseTheNinja, ACES, Unreal10thGAS)에서 실제로 쓰던 관례를 기준으로 정리했다.

---

## 0. 코딩 컨벤션

- C++ 코드는 **언리얼 엔진 기본 코딩 표준(Epic C++ Coding Standard)** 을 따른다.
    - https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine
- 이 문서의 규칙(명명·약어·폴더)과 위 표준이 충돌하면 **이 문서를 우선**한다. 그 외 모든 항목(중괄호, 들여쓰기, `bIsXxx` 불리언 접두사, `const` 정확성, 포인터 표기 등)은 표준을 그대로 따른다.
- 모든 소스 코드와 문서 파일의 줄바꿈은 **CRLF**로 통일한다.

---

## 1. 폴더 생성 규칙

- 새로운 파일을 만들 때 유사한 작업을 하는 파일이 담긴 폴더가 존재한다면 해당 폴더에 생성한다.
- 액터, 컴포넌트, 인터페이스, 위젯과 같은 폴더가 이미 존재한다면 해당 폴더 내부에 파일을 최우선적으로 생성한다.
- 템플릿 코드 폴더(`Variant_Strategy/`, `Variant_TwinStick/`)에는 새 파일을 만들지 않는다.

### 1.1. C++ 기본 폴더 구조

헤더는 `Public/`, 구현은 `Private/`에 같은 하위 경로로 둔다.

```
Source/RA/
├ Public/                       ├ Private/
│ ├ Character/     (플레이어·적 공용 캐릭터 기반)  │ ├ Character/
│ ├ Player/                     │ ├ Player/       ... (Public과 동일 구조)
│ ├ Enemy/
│ ├ Component/
│ ├ Interface/
│ ├ Widget/
│ ├ Data/          (DataAsset, TableRow 구조체)
│ ├ Subsystem/
│ ├ Save/
│ ├ AI/
│ ├ GAS/
│ │ ├ Ability/
│ │ ├ Effect/
│ │ └ Task/
│ ├ Animation/     (AnimInstance, AnimNotify)
│ ├ Item/
│ ├ Level/         (레벨 배치용 액터, 트리거, 볼륨)
│ ├ Rune/          (룬 효과 액터: 장판, 충격파, 넉백, 연쇄)
│ └ Framework/     (GameMode, PlayerController, HUD, PlayerState)
```

### 1.2. 에디터 에셋 폴더 구조 (`Content/RA/`)

에디터에서 만드는 바이너리 에셋(`.uasset`, `.umap`)은 모두 `Content/RA/[LogicName]/` 아래에 만든다.

```
Content/RA/
├ Player/              ← [LogicName] 폴더
│ ├ Animation/         ← 필요하면 하위 폴더 추가
│ └ Input/
├ Rune/
│ ├ Fire/
│ └ Break/
├ Dungeon/
│ └ OldMine/
├ Data/                ← DataTable 원본 CSV (1.3 참고)
│ └ 01_OldMine/
└ Test/                ← 기능 테스트 전용 (AGENTS.md 7장)
```

- **`[LogicName]`**은 그 에셋이 속한 기능·로직 이름을 PascalCase 영문으로 쓴다. (예: `Player`, `Enemy`, `Rune`, `Dungeon`, `Inventory`, `UI`)
- 같은 로직의 폴더가 이미 있으면 그 폴더에 만든다. 새 로직일 때만 새 폴더를 만든다.
- 필요에 따라 하위 폴더를 추가로 만들 수 있다. 하위 폴더 이름도 PascalCase 영문이다. (예: `Rune/Fire/`, `Enemy/MineWorm/`, `Player/Animation/`)
- 예외: 외부 에셋 원본은 `Content/_ExternalAssets/`, 개인 테스트는 `Content/Developers/<이름>/`에 둔다. (4.3 참고)
- 템플릿 폴더(`Content/TopDown/`, `Content/Variant_Strategy/`, `Content/Variant_TwinStick/` 등)에는 새 에셋을 만들지 않는다.

### 1.3. 데이터 원본 폴더 (`Content/RA/Data/`)

DataTable의 원본 CSV는 `Content/RA/Data/` 아래에 둔다. DataTable 에셋(`DT_`)은 1.2대로 로직 폴더에 두고, CSV만 이 폴더에 모은다. (원본 관리 방법은 `Architecture.md` "DataTable 원본은 CSV")

```
Content/RA/Data/
├ 01_OldMine/          ← [맵 번호]_[던전 이름]
│ ├ GridPreset.csv
│ └ Mark.csv
└ 02_PilgrimCorridor/  ← (예시) 다음 던전
```

- **던전 전용 데이터**는 `[맵 번호]_[던전 이름]/` 폴더에 둔다. 맵 번호는 두 자리이고 던전을 추가하는 순서대로 매긴다(옛 광산 = `01`). 던전 이름은 `DA_Dungeon_<이름>`의 `<이름>`과 같게 쓴다.
- **던전에 묶이지 않는 데이터**(룬, 무기, 제작식 등)는 번호 없이 `[LogicName]/` 폴더에 둔다. (예: `Data/Rune/`)
- CSV 파일 이름은 대응하는 DataTable 이름에서 `DT_`와 대상·던전 이름을 뺀 PascalCase로 쓴다. (예: `DT_Dungeon_OldMine_GridPreset` ← `01_OldMine/GridPreset.csv`)
- `Content/` 안에 두는 이유: 에디터가 원본 경로를 에셋 기준 상대 경로로 저장해서, 다른 PC나 체크아웃 위치에서도 Reimport가 같은 파일을 찾는다.

---

## 2. C++ 클래스 명명 규칙

### 2.1. 기본 형식

```
[엔진 접두사] + [카테고리] + [이름] + [부모 접미사]
```

| 요소 | 설명 |
| :--- | :--- |
| **엔진 접두사** | 언리얼 필수 접두사. `A`(Actor 파생), `U`(UObject 파생), `F`(구조체), `I`(인터페이스), `E`(열거형), `T`(템플릿) |
| **카테고리** | 같은 카테고리에 속한 클래스라면 앞에 카테고리를 붙인다. (예: `Rune`, `Enemy`, `Inventory`) |
| **이름** | 클래스가 하는 일 |
| **부모 접미사** | 어떤 계열을 상속받았는지 표시한다. 3.1 표를 따른다. |

### 2.2. 부모 접미사

- 부모 접미사는 **항상 아래 표의 약어로** 쓴다. 풀어 쓰지 않는다. (`AItemActor` ✗ → `AItemAct` ✓)
- 접미사는 **엔진 기반 클래스 계열**을 기준으로 한다.
- 우리가 만든 클래스를 다시 상속할 때도 같은 접미사를 유지한다.
    - 예: `AItemAct` → `AMeteorItemAct`, `UAbilityCooldownWdgt` → `UCloneTechCooldownWdgt`
- 약어를 만드는 방식
    - 여러 단어로 된 클래스는 **머리글자**로 줄인다. (PlayerController → `PC`, DataAsset → `DA`)
    - 한 단어로 된 클래스는 **앞부분**으로 줄인다. (Component → `Comp`, Character → `Char`)
    - 4글자 이하인 이름은 그대로 쓴다. (`Pawn`, `HUD`, `Row`)
- 약어 목록은 3.1의 표를 참고하면 된다.

### 2.3. 카테고리 접두사

같은 카테고리에 속한 클래스는 이름 앞에 카테고리를 붙인다.

```
URuneGE
├ URuneBreakGE
├ URuneGuardGE
├ URuneFireGE
├ URuneGustGE
...

AEnemyChar
├ AEnemyMineWormChar
├ AEnemyOreBeetleChar
...
```

### 2.4. 기타

- 프로젝트 공통 기반 클래스(GameMode, PlayerController, HUD, SaveGame 등)에만 프로젝트 접두사 `RA`를 붙인다. 예: `ARAGM`, `ARAPC`, `URASG`
- 카테고리의 기반 클래스는 카테고리 + 부모 접미사만으로 쓴다. 예: `URuneGE`, `AEnemyChar`
- 파일 이름은 엔진 접두사를 뺀 클래스명과 같게 한다. 예: `URuneFireGE` → `RuneFireGE.h` / `RuneFireGE.cpp`

---

## 3. 약어 목록

- 목록에 없는 약어는 새로 만들지 않는다. 필요하면 이 표에 먼저 추가한다.

### 3.1. 부모 접미사 약어 (항상 약어 사용)


- 표에 없는 부모 클래스를 상속해야 하면, 위 방식으로 약어를 정해 **이 표에 먼저 추가**한 뒤 사용한다.

**게임플레이 프레임워크**

| 부모 클래스 | 접미사 | 예시 |
| :--- | :--- | :--- |
| `AActor` | `Act` | `ADoorButtonAct`, `AItemAct` |
| `ACharacter` | `Char` | `APlayerChar`, `AEnemyChar` |
| `APawn` | `Pawn` | `ACameraPawn` |
| `APlayerController` | `PC` | `ARAPC` |
| `AAIController` | `AIC` | `AEnemyAIC` |
| `AGameModeBase` | `GM` | `ATownGM` |
| `AGameStateBase` | `GS` | `ARAGS` |
| `APlayerState` | `PS` | `ARAPS` |
| `AHUD` | `HUD` | `ARAMainHUD` |
| `APlayerCameraManager` | `PCM` | `ARAPCM` |
| `AVolume` 계열 | `Vol` | `ARoomTriggerVol` |
| `UGameInstance` | `GI` | `URAGI` |
| `USaveGame` | `SG` | `URASG` |

**오브젝트 / 컴포넌트 / UI / 데이터**

| 부모 클래스 | 접미사 | 예시 |
| :--- | :--- | :--- |
| `UObject` | `Obj` | `UItemActionObj` |
| `UActorComponent` / `USceneComponent` 계열 | `Comp` | `URuneCombatComp`, `UInventoryComp` |
| `UUserWidget` | `Wdgt` | `UInventorySlotWdgt`, `UMainWdgt` |
| `UDragDropOperation` | `DDO` | `UInventorySlotDDO` |
| `UInterface` | `Intf` | `UInteractIntf` / `IInteractIntf` |
| `UPrimaryDataAsset` / `UDataAsset` | `DA` | `URuneDA`, `UWeaponDA` |
| `FTableRowBase` | `Row` | `FRecipeRow`, `FEnemyAppearanceRow` |
| `UGameInstanceSubsystem` / `UWorldSubsystem` 등 | `Subsys` | `USaveSubsys`, `UObjectPoolSubsys` |
| `UDeveloperSettings` | `DS` | `UObjectPoolDS` |
| `UAnimInstance` | `AnimInst` | `UPlayerAnimInst` |
| `UCameraShakeBase` | `CS` | `UImpactCS` |
| `UCameraModifier` | `CM` | `UImpactFrameCM` |

> 머리글자로 줄이면 다른 약어와 겹치는 경우는 예외로 앞부분 축약을 쓴다.
> - `UAnimInstance` → `AI`(인공지능)와 겹치므로 `AnimInst`
> - `UAttributeSet` → `AS_`(Animation Sequence 에셋)와 겹치므로 `AttrSet`

**GAS**

| 부모 클래스 | 접미사 | 예시 |
| :--- | :--- | :--- |
| `UGameplayAbility` | `GA` | `URuneFireGA` |
| `UGameplayEffect` | `GE` | `URuneFireGE` |
| `UGameplayCueNotify_Static` / `AGameplayCueNotify_Actor` | `GC` | `URuneFireBurnGC` |
| `UAttributeSet` | `AttrSet` | `UStatAttrSet`, `URuneAttrSet` |
| `UGameplayEffectExecutionCalculation` | `EC` | `UStatDamageEC` |
| `UGameplayModMagnitudeCalculation` | `MMC` | `UDamageMMC` |
| `UAbilityTask` | `AT` | `USlideActorAT` |

**애니메이션 / AI**

| 부모 클래스 | 접미사 | 예시 |
| :--- | :--- | :--- |
| `UAnimNotify` | `AN` | `UComboEndAN` |
| `UAnimNotifyState` | `ANS` | `UParryWindowANS` |
| `UBTTaskNode` | `BTT` | `UChasePlayerBTT` |
| `UBTDecorator` | `BTD` | `UIsInRangeBTD` |
| `UBTService` | `BTS` | `UFindTargetBTS` |

> 이전 프로젝트에서는 `UGAAssassinate`, `UBTTask_ChasePlayer`, `UAnimNotify_ComboEnd`처럼 약어를 **앞에** 붙이거나 `UInventoryComponent`처럼 풀어 썼다.
> 이 프로젝트부터는 **모두 약어 접미사로 통일**한다.
>
> C++ 접미사 약어와 에셋 접두사(4장)는 서로 다른 체계지만, 헷갈리지 않도록 **같은 글자를 다른 뜻으로 쓰지 않는다**.


### 3.2. 이름 본문 약어 (길어질 때만 사용)

- 클래스명이 너무 길어지면(**엔진 접두사와 부모 접미사를 뺀 이름이 25자 초과**) 아래 약어로 대체한다.

| 약어 | 원래 이름 |
| :--- | :--- |
| `AI` | Artificial Intelligence |
| `HUD` | Heads-Up Display |
| `UI` | User Interface |
| `HP` | Health Point |
| `VFX` / `SFX` | Visual / Sound Effects |
| `QTE` | Quick Time Event |
| `Stat` | Statistics (능력치) |
| `Anim` | Animation |
| `Ctrl` | Controller (이름 본문에서만. 접미사로는 쓰지 않는다) |
| `Mgr` | Manager |
| `Def` | Definition |

---

## 4. 에셋 명명 규칙

### 4.1. 기본 형식

```
[접두사]_[대상]_[설명]_[변형]
```

- 각 구간은 PascalCase로 쓰고 `_`로 구분한다.
- **대상**은 그 에셋이 속한 주체(`Player`, `Enemy`, `Boss`, `Rune` 등)이다.
- C++ 클래스를 상속하는 에디터 에셋(블루프린트 등)은 대응하는 C++ 클래스 이름(엔진 접두사 제외)으로 이름을 통일한다. (예: `APlayerChar` → `BP_PlayerChar`)
- 변형이나 번호가 필요하면 마지막에 붙인다. 번호는 두 자리로 쓴다. (`_01`, `_02`)
    - 예: `NS_Player_SwordTrail`, `AM_Enemy_MineWorm_Attack`, `SW_Boss_Walk_04`, `GA_Rune_Fire`

### 4.2. 접두사 표

**블루프린트 / 게임플레이**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `BP_` | Blueprint 클래스 | `BP_PlayerChar` |
| `BPI_` | Blueprint Interface | `BPI_Interact` |
| `BPFL_` | Blueprint Function Library | `BPFL_RuneUtil` |
| `GM_` | GameMode Blueprint | `GM_Town` |
| `PC_` | PlayerController Blueprint | `PC_Player` |
| `WBP_` | Widget Blueprint | `WBP_Inventory_Slot` |
| `ABP_` | Animation Blueprint | `ABP_Player` |
| `DA_` | Data Asset | `DA_Rune_Fire` |
| `DT_` | Data Table | `DT_Recipe` |
| `CT_` | Curve Table | `CT_DamageScale` |
| `CS_` | Camera Shake Blueprint (`UCameraShakeBase` 계열, C++ 접미사 `CS`와 같은 뜻) | `CS_Impact_Heavy` |
| `F_` | Blueprint 구조체 | `F_WeaponState` |
| `E_` | Blueprint 열거형 | `E_RuneType` |

**GAS**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `GA_` | Gameplay Ability | `GA_Player_HammerCombo` |
| `GE_` | Gameplay Effect | `GE_Rune_Fire_Burn` |
| `GC_` | Gameplay Cue | `GC_Rune_Fire_Burn` |

**AI**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `BT_` | Behavior Tree | `BT_Enemy_MineWorm` |
| `BB_` | Blackboard | `BB_Enemy` |
| `ST_` | State Tree | `ST_Enemy_MineWorm` |
| `EQS_` | Environment Query | `EQS_FindFleeLocation` |

**입력**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `IA_` | Input Action | `IA_Attack` |
| `IMC_` | Input Mapping Context | `IMC_Default` |

**메시 / 애니메이션**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `SM_` | Static Mesh | `SM_Mine_Wall_Cracked` |
| `SKM_` | Skeletal Mesh | `SKM_Player` |
| `SK_` | Skeleton | `SK_Mannequin` |
| `PA_` | Physics Asset | `PA_Player` |
| `AS_` | Animation Sequence | `AS_Player_Hammer_Attack_01` |
| `AM_` | Animation Montage | `AM_Player_HammerCombo` |
| `BS_` | Blend Space | `BS_Player_Locomotion` |
| `AO_` | Aim Offset | `AO_Player` |

**머티리얼 / 텍스처**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `M_` | Material | `M_Rune_Glow` |
| `MI_` | Material Instance | `MI_Rune_Glow_Fire` |
| `MF_` | Material Function | `MF_Dissolve` |
| `MPC_` | Material Parameter Collection | `MPC_Global` |
| `PP_` | Post Process Material | `PP_ImpactFrame` |
| `T_` | Texture | `T_Rune_Fire_Icon` |
| `RT_` | Render Target | `RT_Minimap` |

**이펙트 / 사운드**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `NS_` | Niagara System | `NS_Player_SwordTrail` |
| `NE_` | Niagara Emitter | `NE_Spark` |
| `SW_` | Sound Wave | `SW_Enemy_MineWorm_Attack` |
| `SC_` | Sound Class | `SC_SFX` |
| `SA_` | Sound Attenuation | `SA_Enemy_Footstep` |
| `MS_` | MetaSound Source | `MS_Hammer_Hit` |

**레벨 / 시네마틱**

| 접두사 | 에셋 타입 | 예시 |
| :--- | :--- | :--- |
| `Lvl_` | Level (Map) | `Lvl_Town`, `Lvl_OldMine` |
| `LS_` | Level Sequence | `LS_Boss_Intro` |

### 4.3. 주의 사항

- `MM_`, `MF_Unarmed_*` 등은 언리얼 기본 마네킹 애니메이션 이름이다. 직접 만드는 애니메이션은 `AS_`를 쓴다.
- 이전 프로젝트에서 섞여 쓰던 레벨 접두사(`Lv_`, `LV_`)는 `Lvl_`로 통일한다.
- 이전 ACES에서 Blueprint 구조체에 쓰던 `ST_`는 State Tree와 겹치므로, 구조체는 `F_`로 쓴다.
- 마켓플레이스·외부 에셋은 이름을 바꾸지 않고 `Content/_ExternalAssets/` 아래에 원본 그대로 둔다.
- 개인 테스트 에셋은 `Content/Developers/<이름>/`에 둔다. (git에 올라가지 않음)
