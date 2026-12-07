#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "RAPC.generated.h"

class UInputMappingContext;
class UInputAction;
class UUserWidget;
class URuneChoiceWdgt;
class URuneDefinitionDA;
class UInventoryComp;
class UInventoryReplaceWdgt;
class UQuickSlotBarWdgt;
class ALootDropAct;
class ATownFacilityAct;
class UTownFacilityWdgt;
class UInteractPromptWdgt;
class UExpeditionReportWdgt;
class UQuestCompleteWdgt;
class UQuestDefinitionDA;
class USystemMenuWdgt;
class UDamageNumberWdgt;
struct FInputActionValue;

/**
 * 3인칭 플레이어 컨트롤러 (2026-12-03 사용자 결정: 쿼터뷰 → 마우스로 카메라를 돌리는 3인칭, 락온 없음).
 * - 카메라: LookAction(마우스 XY)으로 컨트롤러 Yaw·Pitch를 돌린다(LookSensitivity × 옵션 감도 배율, Pitch는 CameraPitchMin~Max).
 *   폰을 잡을 때 Yaw = 폰 정면, Pitch = InitialCameraPitch. 커서 화면(IsCursorScreenOpen)이 떠 있으면 돌지 않는다.
 * - 커서: 평소에는 숨기고 FInputModeGameOnly. 커서 화면을 열면 ApplyUIInputMode로 커서를 보이고, 닫으면 ApplyGameInputMode로 되돌린다.
 * - 이동: WASD. 카메라가 바라보는 방향(Yaw) 기준으로 이동한다. 캐릭터는 이동 방향을 본다(APlayerChar).
 * - 회피: Ability.Dodge 태그 어빌리티를 활성화한다.
 * - 공격: 모든 공격 공통 규칙. 클릭한 순간의 카메라 Yaw 방향으로 나가고, 그 타가 끝날 때까지 방향이 고정된다.
 *   Ability.Combo가 없으면 폰을 그 방향으로 돌린 뒤 활성화한다(활성화되면 GA가 State.AimLocked로 고정).
 *   진행 중이면 Event.Input.Attack을 보내 다음 타를 예약한다. 이때 EventMagnitude에 클릭 순간의 카메라 Yaw(도)를 담는다.
 * - 조사: E. 폰과 겹친 액터 중 IInteractIntf를 구현하고 CanInteract가 true인 것(가까운 순) 중 고른 대상에 Interact를 부른다.
 *   후보가 여럿이면 지도가 닫혀 있을 때 MapFloorAction(마우스 휠·↑↓)으로 고른 대상을 바꾼다(M3-4, 사용자 요청).
 *   고른 대상이 후보에서 빠지면 가장 가까운 것으로 돌아간다. 전투 잠금 중에는(bBlockInteractDuringCombat) 대상이 없다.
 * - 지도: Tab. MapWidgetClass 위젯(WBP_Dungeon_Map)을 화면에 띄우거나 내린다. 게임은 멈추지 않는다.
 *   지도가 떠 있으면 MapFloorAction(휠 위/↑ = 위층, 휠 아래/↓ = 아래층)으로 볼 층을 넘긴다.
 *   Esc(CloseUIAction)로도 닫는다. 3지선다가 열리면 지도를 닫는다(bCloseMapOnRuneChoice).
 * - 룬 3지선다 (M2-1): BeginPlay에서 URuneChoiceSubsys::OnRuneChoiceRequested·OnRuneChoiceResolved를 구독하고 EndPlay에서 해제한다.
 *   요청이 오면 RuneChoiceWidgetClass(WBP_Rune_Choice, 부모 URuneChoiceWdgt)를 만들어 RuneChoiceWidgetZOrder로 띄우고 SetRequest를 부른 뒤
 *   커서를 보이게 하고 입력 모드를 FInputModeGameAndUI(포커스 = 그 위젯)로, bPauseWhileRuneChoice면 게임을 멈춘다.
 *   끝나면(Resolved) 위젯을 내리고 멈춤을 풀고 입력 모드를 BeginPlay와 같은 게임 입력(ApplyGameInputMode)으로 되돌린다.
 *   위젯이 떠 있는 동안 공격·회피·조사 입력은 무시한다.
 * - 배낭 (M2-5, 본문 T021):
 *   - 지도(Tab)가 떠 있는 동안 공격 입력은 무시한다(배낭 칸 클릭이 공격으로 나가지 않게). 이동·회피는 그대로.
 *   - 퀵슬롯: QuickSlotActions[i](IA_QuickSlot1~3) → 폰 UInventoryComp::UseQuickSlot(i + 1)(퀵슬롯 구역 i번 칸). 3지선다·교체 팝업이 떠 있으면 무시.
 *     QuickSlotBarClass(WBP_HUD_QuickSlotBar)를 BeginPlay에 만들어 늘 띄우고 BindInventory 때 같은 인벤토리에 묶는다(2026-11-30 사용자 결정).
 *   - 교체 팝업: OnPossess·BeginPlay에서 폰의 UInventoryComp::OnPickupBlocked를 구독(폰이 바뀌면 다시)하고, 오면
 *     ReplaceWidgetClass(WBP_Inventory_Replace)를 만들어 ReplaceWidgetZOrder로 띄우고 Open(인벤토리, Drop).
 *     이미 떠 있으면 무시. 3지선다와 같은 입력 모드·커서 처리, bPauseWhileReplace면 게임을 멈춘다.
 *     OnReplaceClosed에서 내리고 멈춤·입력 모드를 되돌린다. 떠 있는 동안 공격·회피·조사·퀵슬롯 입력은 무시한다.
 * - 거점 (M2-3, 2026-11-30 사용자 결정: 거점은 걸어 다니는 레벨):
 *   - bCombatInputEnabled가 false면 공격·회피·퀵슬롯 입력을, bMapInputEnabled가 false면 Tab 지도를 무시한다(거점 PC BP는 둘 다 끈다.
 *     나중에 연습장 볼륨이 SetCombatInputEnabled로 켠다).
 *   - HUDWidgetClasses: BeginPlay에 만들어 늘 띄우는 위젯들(거점: WBP_Town_HUD — 골드·정산 대기).
 *   - 시설 화면: ATownFacilityAct::Interact → OpenFacilityScreen(시설) → 시설의 ScreenClass를 만들어 FacilityWidgetZOrder로 띄우고
 *     SetFacility, 지도는 닫고 입력 모드는 FInputModeGameAndUI(포커스 = 화면), bPauseWhileFacility면 멈춘다. 떠 있는 동안 이동·공격·회피·조사·
 *     퀵슬롯·지도 입력은 무시한다. 화면의 OnCloseRequested(닫기 버튼) 또는 Esc → CloseFacilityScreen → 내리고 멈춤·입력 모드를 되돌린다.
 *     3지선다·교체 팝업이 떠 있으면 열지 않는다. 한 번에 하나만.
 * - 상호작용 안내 (2026-11-30 사용자 요청): 매 틱 E로 상호작용할 대상(FindBestInteractable, OnInteract와 같은 규칙)이 있으면
 *   InteractPromptClass(WBP_HUD_InteractPrompt) 위젯을 띄워 대상 위치 + InteractPromptOffset을 화면에 투영한 자리에 두고,
 *   대상이 바뀔 때 IInteractIntf::GetInteractLabel로 문구를 넣는다. 대상이 없거나 시설 화면·3지선다·교체 팝업이 떠 있으면 숨긴다.
 * - 시스템 메뉴 (M3-2, 사용자 결정 12-02, 본문 T037): Esc(CloseUIAction)를 눌렀을 때 닫을 화면(결과창·시설·지도·교체 팝업)이 하나도 없으면
 *   OpenSystemMenu, 시스템 메뉴가 떠 있으면 CloseSystemMenu. 3지선다가 떠 있거나 폰이 쓰러졌거나 연출 중이면 열지 않는다.
 *   OpenSystemMenu: SystemMenuClass를 만들어 SystemMenuZOrder로 띄우고 OnCloseRequested 구독, 지도 닫기, 상호작용 안내 숨기기,
 *   입력 모드 FInputModeGameAndUI(포커스 = 메뉴), bPauseWhileSystemMenu면 SetPause(true). 떠 있는 동안 이동·전투·조사·지도·퀵슬롯 입력 무시.
 *   CloseSystemMenu: 내리고 멈춤 해제, ApplyGameInputMode.
 * - 튜토리얼 (M3-2, 본문 T037): 입력을 실제로 처리했을 때 UTutorialSubsys::NotifyTutorialEvent — 이동(OnMove, 입력 크기 > 0) = Tutorial.Move,
 *   회피(어빌리티 활성화 성공) = Tutorial.Dodge, 조사(Interact를 부름) = Tutorial.Interact, 지도 열기 = Tutorial.Map, 퀵슬롯 사용 성공 = Tutorial.QuickSlot.
 *   튜토리얼이 없거나 진행 중이 아니면 서브시스템이 무시한다.
 * - 연출 (M3-2, Claude 구현): UCinematicSubsys::OnCinematicStateChanged(true)면 지도·교체 팝업·시스템 메뉴를 닫고 HUD 위젯·퀵슬롯 바·상호작용 안내를 숨기고
 *   이동·전투·조사·지도·Esc 입력을 무시한다(IsInputLocked). false면 HUD를 되돌린다.
 * 입력 에셋과 조준 설정은 블루프린트 기본값에서 지정한다.
 */
UCLASS(abstract)
class RA_API ARAPC : public APlayerController
{
	GENERATED_BODY()

public:
	ARAPC();

	virtual void PlayerTick(float DeltaTime) override;

	// ---- 테스트용 콘솔 명령 (Shipping 빌드에서는 아무 일도 하지 않는다) ----
	// 룬 이름은 룬 정의 에셋 이름(DA_Rune_Fire) 또는 마지막 '_' 뒤 이름(Fire)으로 찾는다(대소문자 무시, 에셋 타입 Rune).
	// 결과는 화면 메시지와 LogRA에 남긴다.

	/** 장착 룬(BaseRunes)을 공백으로 구분한 이름들로 바꾼다. 예: RuneSet Fire Fire Fire */
	UFUNCTION(Exec)
	void RuneSet(const FString& RuneNames);

	/** 임시 룬(RunTempRunes)을 하나 더한다. 예: RuneAddTemp Gust */
	UFUNCTION(Exec)
	void RuneAddTemp(const FString& RuneName);

	// ---- 거점 시설 화면 (M2-3) ----

	/** 시설 화면을 연다. 이미 다른 화면(시설·3지선다·교체 팝업)이 떠 있거나 시설·ScreenClass가 없으면 false */
	bool OpenFacilityScreen(ATownFacilityAct* Facility);

	/** 시설 화면이 떠 있으면 내린다. 내렸으면 true */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CloseFacilityScreen();

	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsFacilityOpen() const { return FacilityWidget != nullptr; }

	// ---- 구출 사망·정산 결과창 (M2-6, 본문 T031) ----

	/**
	 * 폰이 쓰러졌을 때 APlayerChar::HandleDeath가 부른다. bPawnDead = true.
	 * 지도·교체 팝업·시설 화면·결과창을 닫고, 3지선다가 떠 있으면 URuneChoiceSubsys::CancelRuneChoice로 닫고, 멈춰 있으면 풀고(SetPause false),
	 * 상호작용 안내를 숨기고, DeathNoticeClass가 있으면 뷰포트에 띄운다(문구는 WBP). 이후 이동·전투·조사·지도·퀵슬롯·Esc 입력을 모두 무시한다.
	 * 레벨이 바뀌면 PC가 새로 만들어지므로 따로 되돌리지 않는다.
	 */
	void HandlePawnDied();

	UFUNCTION(BlueprintPure, Category = "Rescue")
	bool IsPawnDead() const { return bPawnDead; }

	/**
	 * 정산 결과창을 연다(ReportWidgetClass, UExpeditionSubsys::GetLastReport). BeginPlay에서 HasLastReport면 부른다.
	 * 시설 화면처럼 떠 있는 동안 이동·전투·조사·지도 입력을 무시하고 커서를 보인다(UI·게임 입력 모드). 게임은 멈추지 않는다.
	 * ReportWidgetClass가 없거나 결과가 없거나 이미 다른 화면이 떠 있으면 false.
	 */
	bool OpenReportScreen();

	/**
	 * 결과창을 내리고 UExpeditionSubsys::ClearLastReport. Esc(CloseUIAction)와 결과창 닫기 버튼이 부른다. 내렸으면 true.
	 * 이번 귀환으로 완료한 의뢰 중 CompletionTitle이 있는 것이 있고 QuestCompleteWidgetClass가 있으면 이어서 완료 화면을 띄운다(M3-1).
	 * 결과창이 없고 완료 화면만 떠 있으면 완료 화면을 내린다.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CloseReportScreen();

	/** 결과창 또는 의뢰 완료 화면이 떠 있는가 (떠 있는 동안 이동·전투·조사·지도 입력 무시) */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsReportOpen() const { return ReportWidget != nullptr || QuestCompleteWidget != nullptr; }

	/** 공격·회피·퀵슬롯 입력 켜기/끄기 (거점 연습장 등) */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetCombatInputEnabled(bool bEnabled) { bCombatInputEnabled = bEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetMapInputEnabled(bool bEnabled) { bMapInputEnabled = bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Input")
	bool IsCombatInputEnabled() const { return bCombatInputEnabled; }

	UFUNCTION(BlueprintPure, Category = "Input")
	bool IsMapInputEnabled() const { return bMapInputEnabled; }

	/** 피해 숫자를 월드 위치에 띄운다 (DamageNumberClass, 비우면 없음, 2026-12-03 사용자 요청). ACombatChar가 피해를 받을 때 부른다 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowDamageNumber(FVector WorldLocation, float Damage);

	// ---- 시스템 메뉴 (M3-2, 본문 T037) ----

	/** 시스템 메뉴를 연다. 클래스가 없거나 다른 화면이 떠 있거나 쓰러짐·연출 중이면 false (계약은 클래스 주석) */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool OpenSystemMenu();

	/** 시스템 메뉴가 떠 있으면 내린다. 내렸으면 true */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CloseSystemMenu();

	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsSystemMenuOpen() const { return SystemMenuWidget != nullptr; }

	/** 쓰러졌거나 연출 중이라 플레이어 입력을 받지 않는가 */
	UFUNCTION(BlueprintPure, Category = "Input")
	bool IsInputLocked() const { return bPawnDead || bCinematicPlaying; }

	/** 장착 룬과 임시 룬을 모두 비운다. */
	UFUNCTION(Exec)
	void RuneClear();

	/** 장착 룬·임시 룬과 룬별 중첩 수를 보여 준다. */
	UFUNCTION(Exec)
	void RuneList();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** 폰의 ASC에 이 태그 중 하나라도 있으면 공격 입력 때 폰을 카메라 방향으로 돌리지 않는다 (기본값 State.AimLocked = 공격 중 방향 고정) */
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	FGameplayTagContainer AimTurnBlockedTags;

	/** Vector2D 마우스 이동(IA_Look). X = 오른쪽, Y = 위쪽 */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	/** 마우스 감도 기본값 (입력 1당 도). 플레이어 옵션의 감도 배율(UGameOptionSubsys::GetMouseSensitivityScale)을 곱한다 */
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0"))
	float LookSensitivity = 0.4f;

	/** true면 마우스를 위로 올릴 때 카메라가 아래를 본다 */
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	bool bInvertLookY = false;

	/** 카메라 Pitch 범위 (도, 음수 = 내려다봄) */
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float CameraPitchMin = -60.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float CameraPitchMax = 5.f;

	/** 폰을 잡을 때 카메라 Pitch (Yaw는 폰 정면) */
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float InitialCameraPitch = -20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Vector2D. X = 오른쪽, Y = 앞쪽 */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	/** 조사 (E) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/** 지도 화면 열기/닫기 (Tab) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MapAction;

	/** 지도가 떠 있을 때 볼 층 넘기기 (Axis1D: + = 위층, - = 아래층. 마우스 휠, ↑/↓) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MapFloorAction;

	/**
	 * 열린 화면 닫기 (Esc, IA_CloseUI). 지도 화면이 떠 있으면 닫고, 아니면 교체 팝업을 취소한다. 룬 3지선다는 닫지 않는다(반드시 고른다).
	 * 3지선다·교체 팝업이 게임을 멈춘 동안에도 받도록 IA 에셋의 bTriggerWhenPaused를 켠다(IA_Map도 같다).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CloseUIAction;

	/**
	 * 튜토리얼 건너뛰기 (IA_SkipTutorial, M3-4 사용자 요청: Esc는 메뉴를 열므로 다른 키로). 튜토리얼이 진행 중이고
	 * 커서 화면·연출·사망이 아닐 때 UTutorialSubsys::SkipTutorial. 키는 IMC_Player에서 바꾼다
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SkipTutorialAction;

	/** Tab으로 띄우는 지도 화면 위젯 (WBP_Dungeon_Map, 부모 UDungeonMapWdgt) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MapWidgetClass;

	/** 지도 화면의 뷰포트 Z 순서 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 MapWidgetZOrder = 10;

	/** 룬 3지선다 화면 위젯 (WBP_Rune_Choice, 부모 URuneChoiceWdgt) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URuneChoiceWdgt> RuneChoiceWidgetClass;

	/** 3지선다 화면의 뷰포트 Z 순서 (지도보다 위) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 RuneChoiceWidgetZOrder = 20;

	/** true면 3지선다가 떠 있는 동안 게임을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bPauseWhileRuneChoice = true;

	/** true면 3지선다가 열릴 때 떠 있던 지도 화면을 닫는다(지도가 3지선다를 가리지 않게) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bCloseMapOnRuneChoice = true;

	/** 소비 아이템 퀵슬롯 (IA_QuickSlot1~3). 0번 = 퀵슬롯 1 (README 3장 `1`·`2`·`3`) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<TObjectPtr<UInputAction>> QuickSlotActions;

	/** 배낭이 가득 찼을 때 교체 팝업 (WBP_Inventory_Replace, 부모 UInventoryReplaceWdgt) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UInventoryReplaceWdgt> ReplaceWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 ReplaceWidgetZOrder = 20;

	/** 기본 HUD 퀵슬롯 바(WBP_HUD_QuickSlotBar, 오른쪽 아래). BeginPlay에 만들어 늘 띄우고 폰의 인벤토리에 묶는다. 비우면 띄우지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UQuickSlotBarWdgt> QuickSlotBarClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 QuickSlotBarZOrder = 1;

	/** true면 교체 팝업이 떠 있는 동안 게임을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bPauseWhileReplace = true;

	/** false면 공격·회피·퀵슬롯 입력을 무시한다 (거점 PC BP는 false) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	bool bCombatInputEnabled = true;

	/** false면 Tab 지도 입력을 무시한다 (거점 PC BP는 false) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	bool bMapInputEnabled = true;

	/**
	 * true면 bCombatInputEnabled가 꺼져 있어도 퀵슬롯 1·2·3을 쓴다 (2026-12-03 사용자 요청: 거점에서도 퀵슬롯이 보이고 쓰인다.
	 * 튜토리얼 마지막 단계가 훈련장 밖에서도 끝나게). 쓸 수 없는 아이템(귀환 부적·조명탄)은 어빌리티가 거절한다
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	bool bQuickSlotAlwaysEnabled = false;

	/**
	 * 거점 PC(PC_Player_Town)면 true (M3-4 사용자 결정: 거점 인벤토리 = 탐사 배낭). 폰을 잡을 때 폰의
	 * UInventoryComp::BindTownInventory를 불러 배낭 칸이 FTownState::CarriedInventory와 같이 움직이게 한다
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	bool bSyncTownInventory = false;

	/**
	 * true면 귀환한 지도 정산(UExpeditionSubsys::HasPendingResult)이 남아 있는 동안 커서를 보인다(2026-12-03 사용자 요청: 3인칭이 되며 거점 HUD의
	 * 판매·보관 버튼을 누를 수 없었다). 그동안 카메라는 돌지 않고 이동은 된다. 정산이 끝나면(OnTownStateChanged) 게임 입력으로 돌아간다. 거점 PC BP에서 켠다
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	bool bCursorWhilePendingMap = false;

	/** BeginPlay에 만들어 늘 띄우는 위젯 (거점: WBP_Town_HUD). 퀵슬롯 바와 별개 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TArray<TSubclassOf<UUserWidget>> HUDWidgetClasses;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 HUDWidgetZOrder = 1;

	/** 피해 숫자 위젯 (WBP_HUD_DamageNumber, 부모 UDamageNumberWdgt). 비우면 띄우지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UDamageNumberWdgt> DamageNumberClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 DamageNumberZOrder = 2;

	/** 이 거리(cm) 안에서 DamageNumberStackWindow초 안에 뜬 숫자끼리는 서로 다른 줄(StackIndex)에 놓는다 (2026-12-03 겹침 수정) */
	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0"))
	float DamageNumberStackRadius = 150.f;

	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0"))
	float DamageNumberStackWindow = 0.5f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDamageNumberWdgt>> ActiveDamageNumbers;

	/** 상호작용 안내 위젯 (WBP_HUD_InteractPrompt). 비우면 띄우지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UInteractPromptWdgt> InteractPromptClass;

	/** 대상 액터 위치에서 이만큼 위를 화면에 투영한 자리에 안내를 둔다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FVector InteractPromptOffset = FVector(0.f, 0.f, 120.f);

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 InteractPromptZOrder = 5;

	/** 던전 칸이 전투 잠금 중이면(적이 남아 있으면) 상호작용(E)을 막는다 (M3-4, 사용자 요청: 싸우는 중 계단 안내가 뜨지 않게) */
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	bool bBlockInteractDuringCombat = true;

	/** 시설 화면의 뷰포트 Z 순서 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 FacilityWidgetZOrder = 15;

	/** Esc 시스템 메뉴 (WBP_System_Menu, 부모 USystemMenuWdgt). 던전·거점 PC BP 모두 지정. 비우면 Esc로 열지 않는다 (M3-2) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<USystemMenuWdgt> SystemMenuClass;

	/** 시스템 메뉴의 뷰포트 Z 순서 (모든 화면 위) */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 SystemMenuZOrder = 40;

	/** true면 시스템 메뉴가 떠 있는 동안 게임을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bPauseWhileSystemMenu = true;

	/** true면 시설 화면이 떠 있는 동안 게임을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bPauseWhileFacility = false;

	virtual void OnPossess(APawn* InPawn) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleRuneChoiceRequested(const FRuneChoiceRequest& Request);

	UFUNCTION()
	void HandleRuneChoiceResolved(UObject* Source, URuneDefinitionDA* Chosen);

	/** 3지선다 위젯이 떠 있는지 (입력 무시 판단) */
	bool IsRuneChoiceOpen() const;

	UPROPERTY(Transient)
	TObjectPtr<URuneChoiceWdgt> RuneChoiceWidget;

	/** 폰의 인벤토리 OnPickupBlocked 구독(이전 폰 구독은 해제) */
	void BindInventory(APawn* InPawn);

	UFUNCTION()
	void HandlePickupBlocked(ALootDropAct* Drop);

	void HandleReplaceClosed();

	/** 교체 팝업이 떠 있는지 */
	bool IsReplaceOpen() const;

	void OnQuickSlot(int32 SlotNumber);

	TWeakObjectPtr<UInventoryComp> BoundInventory;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryReplaceWdgt> ReplaceWidget;

	UPROPERTY(Transient)
	TObjectPtr<UQuickSlotBarWdgt> QuickSlotBar;

	void HandleFacilityCloseRequested(UTownFacilityWdgt* Screen);

	/** 폰과 겹친 IInteractIntf 액터 중 CanInteract인 것, 가까운 순. 전투 잠금 중이면(bBlockInteractDuringCombat) 비어 있다 */
	void GatherInteractables(TArray<AActor*>& OutCandidates) const;

	/** E로 상호작용할 대상: 고른 대상(SelectedInteractable)이 후보에 있으면 그것, 아니면 가장 가까운 것. 없으면 nullptr */
	AActor* FindBestInteractable(int32* OutIndex = nullptr, int32* OutCount = nullptr) const;

	/** 후보 안에서 고른 대상을 Step만큼 옮긴다(끝에서 처음으로 돈다). 후보가 둘 이상일 때만 true */
	bool CycleInteractable(int32 Step);

	/** 마우스 휠로 고른 상호작용 대상 */
	TWeakObjectPtr<AActor> SelectedInteractable;

	/** 상호작용 안내 위젯 표시·위치·문구 (PlayerTick) */
	void UpdateInteractPrompt();

	UPROPERTY(Transient)
	TObjectPtr<UInteractPromptWdgt> InteractPrompt;

	TWeakObjectPtr<AActor> InteractPromptTarget;

	UPROPERTY(Transient)
	TObjectPtr<UTownFacilityWdgt> FacilityWidget;

	// ---- 구출 사망·정산 결과창 (M2-6) ----

	/** 쓰러졌을 때 띄우는 안내 ("쓰러졌습니다 — 지나가던 모험가가 당신을 구출합니다" 등은 WBP에 적는다). 던전 PC BP(PC_Player)에 지정 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> DeathNoticeClass;

	/** 거점 도착 때 띄우는 정산 결과창. 거점 PC BP(PC_Player_Town)에 지정 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UExpeditionReportWdgt> ReportWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> DeathNoticeWidget;

	UPROPERTY(Transient)
	TObjectPtr<UExpeditionReportWdgt> ReportWidget;

	/** 결과창 뒤에 띄우는 의뢰 완료 화면 (M3-1, MVP 완료). 거점 PC BP(PC_Player_Town)에 지정 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UQuestCompleteWdgt> QuestCompleteWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UQuestCompleteWdgt> QuestCompleteWidget;

	/** 완료 화면을 띄운다. 클래스·의뢰가 없거나 이미 떠 있으면 false */
	bool OpenQuestCompleteScreen(UQuestDefinitionDA* Quest);

	/** 완료 화면의 닫기 요청 */
	void HandleQuestCompleteCloseRequested(UQuestCompleteWdgt* Screen);

	/** 결과창·완료 화면에 키보드 포커스를 주고 커서를 보인다 */
	void FocusScreen(UUserWidget* Screen);

	bool bPawnDead = false;

	// ---- 시스템 메뉴·연출 (M3-2) ----

	UPROPERTY(Transient)
	TObjectPtr<USystemMenuWdgt> SystemMenuWidget;

	/** 시스템 메뉴의 닫기 요청 (USystemMenuWdgt::OnCloseRequested) */
	void HandleSystemMenuCloseRequested(USystemMenuWdgt* Screen);

	UFUNCTION()
	void HandleCinematicStateChanged(bool bPlaying);

	/** 정산 대기 지도가 생기거나 사라지면 입력 모드를 다시 고른다 (bCursorWhilePendingMap) */
	UFUNCTION()
	void HandleTownStateChangedForCursor();

	/** bCursorWhilePendingMap이고 정산 대기 지도가 있다 */
	bool IsPendingMapCursorActive() const;

	/** 지금 정산 대기 지도 때문에 커서를 보이고 있다 */
	bool bPendingMapCursorShown = false;

	/** HUD 위젯·퀵슬롯 바를 보이거나 숨긴다 (연출) */
	void SetHUDHidden(bool bHide);

	bool bCinematicPlaying = false;

	/** 연출 동안 숨긴 HUD 위젯의 원래 보이기 상태 */
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> SavedHUDVisibility;

	/** 결과창의 닫기 요청 (UExpeditionReportWdgt::OnCloseRequested) */
	void HandleReportCloseRequested(UExpeditionReportWdgt* Screen);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> HUDWidgets;

	void OnMove(const FInputActionValue& Value);
	void OnDodge();
	void OnAttack();
	void OnInteract();
	void OnToggleMap();
	void OnCloseUI();
	void OnSkipTutorial();
	/** 지도 화면이 떠 있으면 내린다. 내렸으면 true */
	bool CloseMap();
	void OnMapFloor(const FInputActionValue& Value);

	/**
	 * 화면을 닫은 뒤의 입력 모드. 커서가 필요한 화면(IsCursorScreenOpen)이 아직 남아 있으면 커서를 보이고 FInputModeGameAndUI를 유지한다.
	 * 없으면 FInputModeGameOnly + 커서 숨김(마우스는 카메라 회전, 2026-12-03 3인칭). BeginPlay와 화면을 닫을 때 쓴다.
	 */
	void ApplyGameInputMode();

	/** 커서를 보이고 FInputModeGameAndUI(포커스 = Screen, 없으면 포커스 없음). 화면을 열 때 쓴다 */
	void ApplyUIInputMode(UUserWidget* Screen);

	/** 지도·시설·결과창·완료 화면·3지선다·교체 팝업·시스템 메뉴 중 하나라도 떠 있으면 true (커서 보임·카메라 회전 막음) */
	bool IsCursorScreenOpen() const;

	void OnLook(const FInputActionValue& Value);

	/** 공격 방향 = 카메라(컨트롤러) Yaw */
	float GetAimYaw() const;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> MapWidget;
};
