#include "Framework/RAPC.h"
#include "Framework/RAProfiling.h"
#include "Subsystem/CinematicSubsys.h"
#include "Widget/SystemMenuWdgt.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "AbilitySystemComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Item/LootDropAct.h"
#include "Level/TownFacilityAct.h"
#include "Widget/TownFacilityWdgt.h"
#include "Widget/InteractPromptWdgt.h"
#include "Widget/InventoryReplaceWdgt.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GAS/RAGameplayTags.h"
#include "InputActionValue.h"
#include "Interface/InteractIntf.h"
#include "Data/QuestDefinitionDA.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/GameOptionSubsys.h"
#include "Subsystem/LoadingScreenSubsys.h"
#include "Subsystem/QuestSubsys.h"
#include "Subsystem/TutorialSubsys.h"
#include "Widget/QuestCompleteWdgt.h"
#include "Widget/DungeonMapWdgt.h"
#include "Widget/ExpeditionReportWdgt.h"
#include "Widget/QuickSlotBarWdgt.h"
#include "Widget/DamageNumberWdgt.h"
#include "Widget/RuneChoiceWdgt.h"
#include "RA.h"

ARAPC::ARAPC()
{
	bShowMouseCursor = false;
	AimTurnBlockedTags.AddTag(RATags::State_AimLocked);
}

void ARAPC::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateInteractPrompt();
}

float ARAPC::GetAimYaw() const
{
	return GetControlRotation().Yaw;
}

void ARAPC::OnLook(const FInputActionValue& Value)
{
	if (IsInputLocked() || IsCursorScreenOpen())
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Axis.IsNearlyZero())
	{
		return;
	}

	float Scale = LookSensitivity;
	if (const UGameOptionSubsys* Options = UGameOptionSubsys::Get(this))
	{
		Scale *= Options->GetMouseSensitivityScale();
	}

	FRotator Rotation = GetControlRotation();
	Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw + Axis.X * Scale);
	const float PitchDelta = Axis.Y * Scale * (bInvertLookY ? -1.f : 1.f);
	Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + PitchDelta, CameraPitchMin, CameraPitchMax);
	Rotation.Roll = 0.f;
	SetControlRotation(Rotation);
}

bool ARAPC::IsInputLocked() const
{
	// 로딩 화면이 덮는 동안에도 잠근다(2026-12-13)
	return bPawnDead || bCinematicPlaying || ULoadingScreenSubsys::IsInputBlocked(this);
}

bool ARAPC::IsCursorScreenOpen() const
{
	return (MapWidget && MapWidget->IsInViewport()) || IsFacilityOpen() || IsReportOpen() || QuestCompleteWidget
		|| IsRuneChoiceOpen() || IsReplaceOpen() || SystemMenuWidget || IsPendingMapCursorActive();
}

void ARAPC::BeginPlay()
{
	RA_PROFILE_SCOPE(RA_PCBeginPlay);
	Super::BeginPlay();
	if (IsLocalController())
	{
		for (const TSubclassOf<UUserWidget>& HUDClass : HUDWidgetClasses)
		{
			if (UUserWidget* HUDWidget = HUDClass ? CreateWidget<UUserWidget>(this, HUDClass) : nullptr)
			{
				HUDWidget->AddToViewport(HUDWidgetZOrder);
				HUDWidgets.Add(HUDWidget);
			}
		}
	}
	if (IsLocalController() && QuickSlotBarClass)
	{
		QuickSlotBar = CreateWidget<UQuickSlotBarWdgt>(this, QuickSlotBarClass);
		if (QuickSlotBar)
		{
			QuickSlotBar->AddToViewport(QuickSlotBarZOrder);
		}
	}
	BindInventory(GetPawn());
	if (QuickSlotBar)
	{
		QuickSlotBar->BindInventory(BoundInventory.Get());
	}

	// 이전 레벨(거점 화면 등)이 남긴 UI 전용 입력 모드를 게임 입력으로 되돌린다. 입력 모드는 레벨을 옮겨도 뷰포트에 남는다.
	if (IsLocalController())
	{
		ApplyGameInputMode();
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	if (URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>())
	{
		RuneChoice->OnRuneChoiceRequested.AddUniqueDynamic(this, &ARAPC::HandleRuneChoiceRequested);
		RuneChoice->OnRuneChoiceResolved.AddUniqueDynamic(this, &ARAPC::HandleRuneChoiceResolved);
	}
	if (ReportWidgetClass)
	{
		OpenReportScreen();
	}
	if (bCursorWhilePendingMap && IsLocalController())
	{
		if (UExpeditionSubsys* Expedition = GetGameInstance() ? GetGameInstance()->GetSubsystem<UExpeditionSubsys>() : nullptr)
		{
			Expedition->OnTownStateChanged.AddUniqueDynamic(this, &ARAPC::HandleTownStateChangedForCursor);
		}
		HandleTownStateChangedForCursor();
	}
	if (UCinematicSubsys* Cinematic = UCinematicSubsys::Get(this))
	{
		Cinematic->OnCinematicStateChanged.AddUniqueDynamic(this, &ARAPC::HandleCinematicStateChanged);
	}
}

void ARAPC::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		UE_LOG(LogRA, Error, TEXT("'%s' Enhanced Input Component를 찾지 못했습니다."), *GetNameSafe(this));
		return;
	}

	for (int32 Index = 0; Index < QuickSlotActions.Num(); ++Index)
	{
		if (QuickSlotActions[Index])
		{
			Input->BindAction(QuickSlotActions[Index], ETriggerEvent::Started, this, &ARAPC::OnQuickSlot, Index + 1);
		}
	}
	if (LookAction)
	{
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ARAPC::OnLook);
	}
	if (MoveAction)
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARAPC::OnMove);
	}
	if (DodgeAction)
	{
		Input->BindAction(DodgeAction, ETriggerEvent::Started, this, &ARAPC::OnDodge);
	}
	if (AttackAction)
	{
		Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ARAPC::OnAttack);
	}
	if (InteractAction)
	{
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ARAPC::OnInteract);
	}
	if (MapAction)
	{
		Input->BindAction(MapAction, ETriggerEvent::Started, this, &ARAPC::OnToggleMap);
	}
	if (CloseUIAction)
	{
		Input->BindAction(CloseUIAction, ETriggerEvent::Started, this, &ARAPC::OnCloseUI);
	}
	if (MapFloorAction)
	{
		Input->BindAction(MapFloorAction, ETriggerEvent::Started, this, &ARAPC::OnMapFloor);
	}
	if (SkipTutorialAction)
	{
		Input->BindAction(SkipTutorialAction, ETriggerEvent::Started, this, &ARAPC::OnSkipTutorial);
	}
}

void ARAPC::OnSkipTutorial()
{
	if (IsInputLocked() || IsCursorScreenOpen())
	{
		return;
	}
	UTutorialSubsys* Tutorial = GetWorld() ? GetWorld()->GetSubsystem<UTutorialSubsys>() : nullptr;
	if (Tutorial && Tutorial->IsTutorialActive())
	{
		Tutorial->SkipTutorial();
	}
}

void ARAPC::OnMove(const FInputActionValue& Value)
{
	if (IsInputLocked() || SystemMenuWidget || IsFacilityOpen() || IsReportOpen())
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!ControlledPawn || ControlledPawn->IsMoveInputIgnored() || Axis.IsNearlyZero())
	{
		return;
	}

	const float CameraYaw = PlayerCameraManager ? PlayerCameraManager->GetCameraRotation().Yaw : GetControlRotation().Yaw;
	const FRotator YawRotation(0.f, CameraYaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	ControlledPawn->AddMovementInput(Forward, Axis.Y);
	ControlledPawn->AddMovementInput(Right, Axis.X);
	if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
	{
		Tutorial->NotifyTutorialEvent(RATags::Tutorial_Move);
	}
}

void ARAPC::OnDodge()
{
	if (IsInputLocked() || SystemMenuWidget || !bCombatInputEnabled || IsFacilityOpen() || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen())
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn()))
	{
		if (ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(RATags::Ability_Dodge)))
		{
			if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
			{
				Tutorial->NotifyTutorialEvent(RATags::Tutorial_Dodge);
			}
		}
	}
}

void ARAPC::OnAttack()
{
	if (IsInputLocked() || SystemMenuWidget || !bCombatInputEnabled || IsFacilityOpen() || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen()
		|| (MapWidget && MapWidget->IsInViewport()))
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledPawn);
	if (!ASC)
	{
		return;
	}

	// 클릭한 순간의 카메라 Yaw 방향 (3인칭, 2026-12-03).
	const float AimYaw = GetAimYaw();

	// 콤보가 이미 진행 중이면 다음 타를 예약하고(방향은 그 타가 시작될 때 적용), 아니면 그 방향으로 돌고 새로 시작한다.
	if (ASC->HasMatchingGameplayTag(RATags::Ability_Combo))
	{
		FGameplayEventData Payload;
		Payload.EventTag = RATags::Event_Input_Attack;
		Payload.Instigator = ControlledPawn;
		Payload.EventMagnitude = AimYaw;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(ControlledPawn, RATags::Event_Input_Attack, Payload);
		return;
	}

	if (!ASC->HasAnyMatchingGameplayTags(AimTurnBlockedTags) && !ASC->HasMatchingGameplayTag(RATags::State_Dodging))
	{
		ControlledPawn->SetActorRotation(FRotator(0.f, AimYaw, 0.f));
	}
	ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(RATags::Ability_Combo));
}

void ARAPC::OnInteract()
{
	if (IsInputLocked() || SystemMenuWidget || IsFacilityOpen() || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen())
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	AActor* Best = FindBestInteractable();

	if (Best)
	{
		IInteractIntf::Execute_Interact(Best, ControlledPawn);
		if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
		{
			Tutorial->NotifyTutorialEvent(RATags::Tutorial_Interact);
		}
	}
}

void ARAPC::OnToggleMap()
{
	if (IsInputLocked() || SystemMenuWidget || !bMapInputEnabled || IsFacilityOpen() || IsReportOpen())
	{
		return;
	}

	if (!MapWidget)
	{
		if (!MapWidgetClass)
		{
			UE_LOG(LogRA, Warning, TEXT("'%s' MapWidgetClass가 비어 있어 지도를 띄우지 못했습니다."), *GetNameSafe(this));
			return;
		}
		MapWidget = CreateWidget<UUserWidget>(this, MapWidgetClass);
		if (!MapWidget)
		{
			return;
		}
	}

	if (MapWidget->IsInViewport())
	{
		MapWidget->RemoveFromParent();
		ApplyGameInputMode();
	}
	else
	{
		MapWidget->AddToViewport(MapWidgetZOrder);
		ApplyUIInputMode(nullptr);
		if (MapWidget->IsInViewport())
		{
			if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
			{
				Tutorial->NotifyTutorialEvent(RATags::Tutorial_Map);
			}
		}
	}
}

bool ARAPC::CloseMap()
{
	if (!MapWidget || !MapWidget->IsInViewport())
	{
		return false;
	}
	MapWidget->RemoveFromParent();
	ApplyGameInputMode();
	return true;
}

void ARAPC::OnCloseUI()
{
	if (CloseSystemMenu() || IsInputLocked() || CloseReportScreen() || CloseFacilityScreen() || CloseMap())
	{
		return;
	}
	if (IsReplaceOpen())
	{
		// 취소와 같다: 주우려던 드롭은 바닥에 남는다.
		HandleReplaceClosed();
		return;
	}
	if (!IsRuneChoiceOpen())
	{
		OpenSystemMenu();
	}
}

void ARAPC::OnMapFloor(const FInputActionValue& Value)
{
	if (IsInputLocked() || SystemMenuWidget || IsFacilityOpen() || IsReportOpen())
	{
		return;
	}

	UDungeonMapWdgt* DungeonMap = Cast<UDungeonMapWdgt>(MapWidget);
	const float Axis = Value.Get<float>();
	if (FMath::IsNearlyZero(Axis))
	{
		return;
	}
	if (!DungeonMap || !DungeonMap->IsInViewport())
	{
		// 지도가 닫혀 있으면 겹친 상호작용 대상을 바꾼다 (휠 위 = 이전, 휠 아래 = 다음)
		if (!IsCursorScreenOpen() && CycleInteractable(Axis > 0.f ? -1 : 1))
		{
			UpdateInteractPrompt();
		}
		return;
	}

	// + = 위층(층 번호 감소), - = 아래층
	DungeonMap->ShiftViewedFloor(Axis > 0.f ? -1 : 1);
}

void ARAPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UExpeditionSubsys* Expedition = GetGameInstance() ? GetGameInstance()->GetSubsystem<UExpeditionSubsys>() : nullptr)
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &ARAPC::HandleTownStateChangedForCursor);
	}
	if (UCinematicSubsys* Cinematic = UCinematicSubsys::Get(this))
	{
		Cinematic->OnCinematicStateChanged.RemoveDynamic(this, &ARAPC::HandleCinematicStateChanged);
	}
	CloseSystemMenu();
	if (DeathNoticeWidget)
	{
		DeathNoticeWidget->RemoveFromParent();
		DeathNoticeWidget = nullptr;
	}
	if (ReportWidget)
	{
		ReportWidget->OnCloseRequested.RemoveAll(this);
		ReportWidget->RemoveFromParent();
		ReportWidget = nullptr;
	}
	if (QuestCompleteWidget)
	{
		QuestCompleteWidget->OnCloseRequested.RemoveAll(this);
		QuestCompleteWidget->RemoveFromParent();
		QuestCompleteWidget = nullptr;
	}
	CloseFacilityScreen();
	for (UUserWidget* HUDWidget : HUDWidgets)
	{
		if (HUDWidget)
		{
			HUDWidget->RemoveFromParent();
		}
	}
	HUDWidgets.Reset();
	BindInventory(nullptr);
	if (QuickSlotBar)
	{
		QuickSlotBar->RemoveFromParent();
		QuickSlotBar = nullptr;
	}
	HandleReplaceClosed();
	if (URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>())
	{
		RuneChoice->OnRuneChoiceRequested.RemoveDynamic(this, &ARAPC::HandleRuneChoiceRequested);
		RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &ARAPC::HandleRuneChoiceResolved);
	}
	if (RuneChoiceWidget)
	{
		HandleRuneChoiceResolved(nullptr, nullptr);
	}
	if (MapWidget)
	{
		MapWidget->RemoveFromParent();
		MapWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ARAPC::HandleRuneChoiceRequested(const FRuneChoiceRequest& Request)
{
	if (!IsLocalController() || bPawnDead || IsReportOpen() || Request.Chooser.Get() != GetPawn()
		|| !Request.Chooser.IsValid() || IsRuneChoiceOpen())
	{
		return;
	}

	const URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
	if (!RuneChoice || !RuneChoice->HasPendingChoice())
	{
		return;
	}
	// Give the pending rune choice priority. The unclaimed drop stays in the world.
	HandleReplaceClosed();
	if (RuneChoiceWidgetClass)
	{
		RuneChoiceWidget = CreateWidget<URuneChoiceWdgt>(this, RuneChoiceWidgetClass);
	}
	if (!RuneChoiceWidget)
	{
		UE_LOG(LogRA, Warning, TEXT("'%s' 룬 선택 위젯을 만들 수 없습니다. RuneChoiceWidgetClass를 확인하세요."), *GetNameSafe(this));
		return;
	}

	if (bCloseMapOnRuneChoice)
	{
		CloseMap();
	}
	RuneChoiceWidget->SetIsFocusable(true);
	RuneChoiceWidget->AddToViewport(RuneChoiceWidgetZOrder);
	if (!IsRuneChoiceOpen())
	{
		return;
	}
	RuneChoiceWidget->SetRequest(Request);

	ApplyUIInputMode(RuneChoiceWidget);
	if (bPauseWhileRuneChoice)
	{
		SetPause(true);
	}
}

void ARAPC::HandleRuneChoiceResolved(UObject* Source, URuneDefinitionDA* Chosen)
{
	if (!RuneChoiceWidget)
	{
		return;
	}

	RuneChoiceWidget->RemoveFromParent();
	RuneChoiceWidget = nullptr;
	if (bPauseWhileRuneChoice)
	{
		SetPause(false);
	}

	ApplyGameInputMode();
}

void ARAPC::ApplyGameInputMode()
{
	if (IsCursorScreenOpen())
	{
		// 아직 떠 있는 화면이 있으면 커서를 유지한다(포커스는 그 화면이 가진 그대로).
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
		return;
	}
	// 3인칭: 커서를 숨기고 마우스는 카메라 회전에 쓴다.
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void ARAPC::ApplyUIInputMode(UUserWidget* Screen)
{
	FInputModeGameAndUI InputMode;
	if (Screen)
	{
		InputMode.SetWidgetToFocus(Screen->TakeWidget());
	}
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		// 숨겨 두었던 커서가 화면 가운데에서 나오게 한다.
		if (LocalPlayer->ViewportClient && LocalPlayer->ViewportClient->Viewport)
		{
			const FIntPoint Size = LocalPlayer->ViewportClient->Viewport->GetSizeXY();
			SetMouseLocation(Size.X / 2, Size.Y / 2);
		}
	}
}

bool ARAPC::IsRuneChoiceOpen() const
{
	return RuneChoiceWidget != nullptr;
}

// ---- 배낭 (M2-5, 본문 T021) ----

void ARAPC::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindInventory(InPawn);
	if (InPawn)
	{
		// 카메라는 폰 정면에서 시작한다.
		SetControlRotation(FRotator(FMath::Clamp(InitialCameraPitch, CameraPitchMin, CameraPitchMax), InPawn->GetActorRotation().Yaw, 0.f));
	}
}

void ARAPC::BindInventory(APawn* InPawn)
{
	UInventoryComp* Inventory = InPawn ? InPawn->FindComponentByClass<UInventoryComp>() : nullptr;
	if (Inventory == BoundInventory.Get())
	{
		return;
	}
	HandleReplaceClosed();
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnPickupBlocked.RemoveDynamic(this, &ARAPC::HandlePickupBlocked);
	}
	BoundInventory = Inventory;
	if (Inventory)
	{
		Inventory->OnPickupBlocked.AddUniqueDynamic(this, &ARAPC::HandlePickupBlocked);
		if (bSyncTownInventory)
		{
			Inventory->BindTownInventory();
		}
	}
	if (QuickSlotBar)
	{
		QuickSlotBar->BindInventory(Inventory);
	}
}

void ARAPC::HandlePickupBlocked(ALootDropAct* Drop)
{
	if (!IsLocalController() || bPawnDead || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen()
		|| !IsValid(Drop) || !BoundInventory.IsValid() || BoundInventory->GetOwner() != GetPawn())
	{
		return;
	}
	if (!ReplaceWidgetClass)
	{
		UE_LOG(LogRA, Warning, TEXT("ReplaceWidgetClass is missing on %s."), *GetNameSafe(this));
		return;
	}
	ReplaceWidget = CreateWidget<UInventoryReplaceWdgt>(this, ReplaceWidgetClass);
	if (!ReplaceWidget)
	{
		return;
	}
	ReplaceWidget->OnReplaceClosed.AddUObject(this, &ARAPC::HandleReplaceClosed);
	ReplaceWidget->SetIsFocusable(true);
	ReplaceWidget->AddToViewport(ReplaceWidgetZOrder);
	ReplaceWidget->Open(BoundInventory.Get(), Drop);

	ApplyUIInputMode(ReplaceWidget);
	if (bPauseWhileReplace)
	{
		SetPause(true);
	}
}

void ARAPC::HandleReplaceClosed()
{
	if (!ReplaceWidget)
	{
		return;
	}
	ReplaceWidget->OnReplaceClosed.RemoveAll(this);
	ReplaceWidget->RemoveFromParent();
	ReplaceWidget = nullptr;
	if (bPauseWhileReplace)
	{
		SetPause(false);
	}
	ApplyGameInputMode();
}

bool ARAPC::IsReplaceOpen() const
{
	return ReplaceWidget != nullptr;
}

void ARAPC::ShowDamageNumber(FVector WorldLocation, float Damage)
{
	if (!IsLocalController() || !DamageNumberClass || Damage <= 0.f)
	{
		return;
	}

	// 같은 자리에 거의 동시에 뜬 숫자가 쓰는 줄을 피해 가장 낮은 빈 줄에 놓는다.
	ActiveDamageNumbers.RemoveAll([](const UDamageNumberWdgt* Number) { return !Number || !Number->IsInViewport(); });
	TSet<int32> UsedRows;
	for (const UDamageNumberWdgt* Number : ActiveDamageNumbers)
	{
		if (Number->GetAge() <= DamageNumberStackWindow
			&& FVector::DistSquared(Number->GetWorldLocation(), WorldLocation) <= FMath::Square(DamageNumberStackRadius))
		{
			UsedRows.Add(Number->GetStackIndex());
		}
	}
	int32 Row = 0;
	while (UsedRows.Contains(Row))
	{
		++Row;
	}

	if (UDamageNumberWdgt* Number = CreateWidget<UDamageNumberWdgt>(this, DamageNumberClass))
	{
		Number->AddToViewport(DamageNumberZOrder);
		Number->Setup(WorldLocation, Damage, Row);
		ActiveDamageNumbers.Add(Number);
	}
}

void ARAPC::OnQuickSlot(int32 SlotNumber)
{
	if (!IsInputLocked() && !SystemMenuWidget && (bCombatInputEnabled || bQuickSlotAlwaysEnabled) && !IsFacilityOpen() && !IsReportOpen() && !IsRuneChoiceOpen()
		&& !IsReplaceOpen() && BoundInventory.IsValid() && BoundInventory->GetOwner() == GetPawn()
		&& BoundInventory->UseQuickSlot(SlotNumber))
	{
		if (UTutorialSubsys* Tutorial = GetWorld()->GetSubsystem<UTutorialSubsys>())
		{
			Tutorial->NotifyTutorialEvent(RATags::Tutorial_QuickSlot);
		}
	}
}

// ---- 테스트용 콘솔 명령 ----

#if !UE_BUILD_SHIPPING
namespace
{
	/** 룬 정의 에셋을 이름으로 찾는다. 에셋 이름 그대로이거나, 마지막 '_' 뒤 이름이 같으면 맞는 것으로 본다(대소문자 무시). */
	URuneDefinitionDA* FindRuneByName(const FString& Name)
	{
		if (Name.IsEmpty() || !UAssetManager::IsInitialized())
		{
			return nullptr;
		}

		TArray<FPrimaryAssetId> RuneIds;
		UAssetManager::Get().GetPrimaryAssetIdList(FPrimaryAssetType(TEXT("Rune")), RuneIds);
		for (const FPrimaryAssetId& Id : RuneIds)
		{
			const FString AssetName = Id.PrimaryAssetName.ToString();
			int32 Underscore = INDEX_NONE;
			const FString ShortName = AssetName.FindLastChar(TEXT('_'), Underscore) ? AssetName.Mid(Underscore + 1) : AssetName;
			if (AssetName.Equals(Name, ESearchCase::IgnoreCase) || ShortName.Equals(Name, ESearchCase::IgnoreCase))
			{
				const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(Id);
				return Cast<URuneDefinitionDA>(Path.TryLoad());
			}
		}
		return nullptr;
	}

	URuneCombatComp* FindRuneComp(const APlayerController& PC)
	{
		const APawn* ControlledPawn = PC.GetPawn();
		return ControlledPawn ? ControlledPawn->FindComponentByClass<URuneCombatComp>() : nullptr;
	}

	void ReportRuneCheat(APlayerController& PC, const FString& Message)
	{
		UE_LOG(LogRA, Log, TEXT("[RuneCheat] %s"), *Message);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 6.f, FColor::Cyan, Message);
		}
	}

	FString DescribeRunes(const URuneCombatComp& RuneComp)
	{
		auto JoinNames = [](const TArray<URuneDefinitionDA*>& Runes)
		{
			TArray<FString> Names;
			for (const URuneDefinitionDA* Rune : Runes)
			{
				Names.Add(GetNameSafe(Rune));
			}
			return Names.IsEmpty() ? FString(TEXT("(없음)")) : FString::Join(Names, TEXT(", "));
		};

		TArray<FString> Stacks;
		for (const TPair<FName, int32>& Pair : RuneComp.GetRuneStacks())
		{
			Stacks.Add(FString::Printf(TEXT("%s×%d"), *Pair.Key.ToString(), Pair.Value));
		}
		return FString::Printf(TEXT("장착: %s / 임시: %s / 중첩: %s"), *JoinNames(RuneComp.GetBaseRunes()), *JoinNames(RuneComp.GetRunTempRunes()),
			Stacks.IsEmpty() ? TEXT("(없음)") : *FString::Join(Stacks, TEXT(" ")));
	}
}
#endif

void ARAPC::RuneSet(const FString& RuneNames)
{
#if !UE_BUILD_SHIPPING
	URuneCombatComp* RuneComp = FindRuneComp(*this);
	if (!RuneComp)
	{
		ReportRuneCheat(*this, TEXT("RuneSet: 폰에 RuneCombatComp가 없습니다."));
		return;
	}

	TArray<FString> Names;
	RuneNames.ParseIntoArrayWS(Names);
	TArray<URuneDefinitionDA*> NewRunes;
	for (const FString& Name : Names)
	{
		if (URuneDefinitionDA* Rune = FindRuneByName(Name))
		{
			NewRunes.Add(Rune);
		}
		else
		{
			ReportRuneCheat(*this, FString::Printf(TEXT("RuneSet: 룬 '%s'를 찾지 못했습니다."), *Name));
		}
	}
	RuneComp->SetBaseRunes(NewRunes);
	ReportRuneCheat(*this, DescribeRunes(*RuneComp));
#endif
}

void ARAPC::RuneAddTemp(const FString& RuneName)
{
#if !UE_BUILD_SHIPPING
	URuneCombatComp* RuneComp = FindRuneComp(*this);
	URuneDefinitionDA* Rune = FindRuneByName(RuneName.TrimStartAndEnd());
	if (!RuneComp || !Rune)
	{
		ReportRuneCheat(*this, FString::Printf(TEXT("RuneAddTemp: %s"), RuneComp ? *FString::Printf(TEXT("룬 '%s'를 찾지 못했습니다."), *RuneName) : TEXT("폰에 RuneCombatComp가 없습니다.")));
		return;
	}
	RuneComp->AddRunTempRune(Rune);
	ReportRuneCheat(*this, DescribeRunes(*RuneComp));
#endif
}

void ARAPC::RuneClear()
{
#if !UE_BUILD_SHIPPING
	if (URuneCombatComp* RuneComp = FindRuneComp(*this))
	{
		RuneComp->SetBaseRunes({});
		RuneComp->ClearRunTempRunes();
		ReportRuneCheat(*this, DescribeRunes(*RuneComp));
	}
#endif
}

void ARAPC::RuneList()
{
#if !UE_BUILD_SHIPPING
	if (const URuneCombatComp* RuneComp = FindRuneComp(*this))
	{
		ReportRuneCheat(*this, DescribeRunes(*RuneComp));
	}
	else
	{
		ReportRuneCheat(*this, TEXT("RuneList: 폰에 RuneCombatComp가 없습니다."));
	}
#endif
}

// ---- 거점 시설 화면 (M2-3) ----

bool ARAPC::OpenFacilityScreen(ATownFacilityAct* Facility)
{
	if (!IsLocalController() || bPawnDead || !IsValid(Facility) || !Facility->GetScreenClass()
		|| IsFacilityOpen() || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen())
	{
		return false;
	}

	FacilityWidget = CreateWidget<UTownFacilityWdgt>(this, Facility->GetScreenClass());
	if (!FacilityWidget)
	{
		return false;
	}

	CloseMap();
	FacilityWidget->OnCloseRequested.AddUObject(this, &ARAPC::HandleFacilityCloseRequested);
	FacilityWidget->AddToViewport(FacilityWidgetZOrder);
	FacilityWidget->SetFacility(Facility);

	ApplyUIInputMode(FacilityWidget);
	if (bPauseWhileFacility)
	{
		SetPause(true);
	}
	return true;
}

bool ARAPC::CloseFacilityScreen()
{
	if (!FacilityWidget)
	{
		return false;
	}

	FacilityWidget->OnCloseRequested.RemoveAll(this);
	FacilityWidget->RemoveFromParent();
	FacilityWidget = nullptr;
	if (bPauseWhileFacility)
	{
		SetPause(false);
	}
	ApplyGameInputMode();
	return true;
}

void ARAPC::HandleFacilityCloseRequested(UTownFacilityWdgt* Screen)
{
	if (Screen == FacilityWidget)
	{
		CloseFacilityScreen();
	}
}

// ---- 상호작용 안내 ----

void ARAPC::GatherInteractables(TArray<AActor*>& OutCandidates) const
{
	OutCandidates.Reset();
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}
	if (bBlockInteractDuringCombat)
	{
		const UDungeonSubsys* Dungeon = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
		if (Dungeon && Dungeon->IsCombatLocked())
		{
			return;
		}
	}

	TArray<AActor*> Overlapping;
	ControlledPawn->GetOverlappingActors(Overlapping);
	for (AActor* Actor : Overlapping)
	{
		if (Actor && Actor->Implements<UInteractIntf>() && IInteractIntf::Execute_CanInteract(Actor, ControlledPawn))
		{
			OutCandidates.AddUnique(Actor);
		}
	}
	const FVector PawnLocation = ControlledPawn->GetActorLocation();
	OutCandidates.Sort([&PawnLocation](const AActor& A, const AActor& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), PawnLocation) < FVector::DistSquared2D(B.GetActorLocation(), PawnLocation);
	});
}

AActor* ARAPC::FindBestInteractable(int32* OutIndex, int32* OutCount) const
{
	TArray<AActor*> Candidates;
	GatherInteractables(Candidates);
	int32 Index = Candidates.IsEmpty() ? INDEX_NONE : 0;
	if (AActor* Selected = SelectedInteractable.Get())
	{
		const int32 SelectedIndex = Candidates.IndexOfByKey(Selected);
		if (SelectedIndex != INDEX_NONE)
		{
			Index = SelectedIndex;
		}
	}
	if (OutIndex)
	{
		*OutIndex = Index;
	}
	if (OutCount)
	{
		*OutCount = Candidates.Num();
	}
	return Candidates.IsValidIndex(Index) ? Candidates[Index] : nullptr;
}

bool ARAPC::CycleInteractable(int32 Step)
{
	TArray<AActor*> Candidates;
	GatherInteractables(Candidates);
	if (Candidates.Num() < 2)
	{
		return false;
	}
	int32 Index = 0;
	FindBestInteractable(&Index);
	const int32 Num = Candidates.Num();
	Index = ((FMath::Max(Index, 0) + Step) % Num + Num) % Num;
	SelectedInteractable = Candidates[Index];
	return true;
}

void ARAPC::UpdateInteractPrompt()
{
	if (!IsLocalController() || !InteractPromptClass)
	{
		return;
	}

	AActor* Target = (IsInputLocked() || SystemMenuWidget || IsFacilityOpen() || IsReportOpen() || IsRuneChoiceOpen() || IsReplaceOpen())
		? nullptr : FindBestInteractable();
	FVector2D ScreenPos = FVector2D::ZeroVector;
	if (Target && !ProjectWorldLocationToScreen(Target->GetActorLocation() + InteractPromptOffset, ScreenPos, true))
	{
		Target = nullptr;
	}

	if (!Target)
	{
		if (InteractPrompt && InteractPrompt->IsInViewport())
		{
			InteractPrompt->RemoveFromParent();
		}
		InteractPromptTarget.Reset();
		return;
	}

	if (!InteractPrompt)
	{
		InteractPrompt = CreateWidget<UInteractPromptWdgt>(this, InteractPromptClass);
		if (!InteractPrompt)
		{
			return;
		}
		InteractPrompt->SetAlignmentInViewport(FVector2D(0.5f, 1.f));
	}
	if (!InteractPrompt->IsInViewport())
	{
		InteractPrompt->AddToViewport(InteractPromptZOrder);
	}
	if (InteractPromptTarget.Get() != Target)
	{
		InteractPromptTarget = Target;
		InteractPrompt->SetLabel(IInteractIntf::Execute_GetInteractLabel(Target, GetPawn()));
	}
	InteractPrompt->SetPositionInViewport(ScreenPos, false);
}

// ============================================================================
// 구출 사망·정산 결과창 (M2-6)
// ============================================================================

void ARAPC::HandlePawnDied()
{
	if (bPawnDead)
	{
		return;
	}
	bPawnDead = true;

	CloseSystemMenu();
	CloseMap();
	HandleReplaceClosed();
	CloseFacilityScreen();
	CloseReportScreen();
	if (IsRuneChoiceOpen())
	{
		URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
		if (!RuneChoice || !RuneChoice->CancelRuneChoice())
		{
			// 빈 소켓이 있으면 선택 취소가 거절된다. 위젯은 즉시 닫고 요청은 월드 종료 때 정리한다.
			HandleRuneChoiceResolved(nullptr, nullptr);
		}
	}
	if (IsPaused())
	{
		SetPause(false);
	}
	UpdateInteractPrompt();

	if (IsLocalController() && DeathNoticeClass)
	{
		DeathNoticeWidget = CreateWidget<UUserWidget>(this, DeathNoticeClass);
		if (DeathNoticeWidget)
		{
			DeathNoticeWidget->AddToViewport(FacilityWidgetZOrder);
		}
	}
}

bool ARAPC::OpenReportScreen()
{
	if (!IsLocalController() || bPawnDead || !ReportWidgetClass || IsReportOpen() || IsFacilityOpen()
		|| IsRuneChoiceOpen() || IsReplaceOpen() || (MapWidget && MapWidget->IsInViewport()))
	{
		UE_LOG(LogRA, Warning, TEXT("[Report] 결과창을 열지 않음: Local=%d Dead=%d Class=%s Open=%d Facility=%d Choice=%d Replace=%d"),
			IsLocalController(), bPawnDead, *GetNameSafe(ReportWidgetClass), IsReportOpen(), IsFacilityOpen(), IsRuneChoiceOpen(), IsReplaceOpen());
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	if (!Expedition || !Expedition->HasLastReport())
	{
		return false;
	}
	UE_LOG(LogRA, Log, TEXT("[Report] 결과창 열기: 생존=%d"), Expedition->GetLastReport().bSurvived);

	UExpeditionReportWdgt* Screen = CreateWidget<UExpeditionReportWdgt>(this, ReportWidgetClass);
	if (!Screen)
	{
		return false;
	}

	ReportWidget = Screen;
	Screen->ShowReport(Expedition->GetLastReport());
	if (ReportWidget != Screen)
	{
		return false;
	}
	Screen->OnCloseRequested.AddUObject(this, &ARAPC::HandleReportCloseRequested);
	Screen->SetIsFocusable(true);
	Screen->AddToViewport(FacilityWidgetZOrder);
	if (ReportWidget != Screen)
	{
		return false;
	}
	FocusScreen(Screen);
	return true;
}

void ARAPC::FocusScreen(UUserWidget* Screen)
{
	if (!Screen)
	{
		return;
	}
	ApplyUIInputMode(Screen);
	UpdateInteractPrompt();
}

bool ARAPC::CloseReportScreen()
{
	if (!ReportWidget)
	{
		// 결과창 뒤의 의뢰 완료 화면만 떠 있으면 그것을 내린다.
		if (!QuestCompleteWidget)
		{
			return false;
		}
		QuestCompleteWidget->OnCloseRequested.RemoveAll(this);
		QuestCompleteWidget->RemoveFromParent();
		QuestCompleteWidget = nullptr;
		ApplyGameInputMode();
		return true;
	}

	ReportWidget->OnCloseRequested.RemoveAll(this);
	ReportWidget->RemoveFromParent();
	ReportWidget = nullptr;

	TArray<FPrimaryAssetId> CompletedQuests;
	UGameInstance* GameInstance = GetGameInstance();
	if (UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr)
	{
		CompletedQuests = Expedition->GetLastReport().CompletedQuests;
		Expedition->ClearLastReport();
	}

	// 의뢰 완료 화면 (M3-1, MVP 완료)
	if (OpenQuestCompleteScreen(UQuestSubsys::FindCompletionQuest(CompletedQuests)))
	{
		return true;
	}
	ApplyGameInputMode();
	return true;
}

bool ARAPC::OpenQuestCompleteScreen(UQuestDefinitionDA* Quest)
{
	if (!IsLocalController() || !Quest || !QuestCompleteWidgetClass || QuestCompleteWidget)
	{
		return false;
	}

	UQuestCompleteWdgt* Screen = CreateWidget<UQuestCompleteWdgt>(this, QuestCompleteWidgetClass);
	if (!Screen)
	{
		return false;
	}

	QuestCompleteWidget = Screen;
	Screen->ShowQuest(Quest);
	Screen->OnCloseRequested.AddUObject(this, &ARAPC::HandleQuestCompleteCloseRequested);
	Screen->SetIsFocusable(true);
	Screen->AddToViewport(FacilityWidgetZOrder);
	FocusScreen(Screen);
	UE_LOG(LogRA, Log, TEXT("[Quest] 완료 화면: %s"), *Quest->GetName());
	return true;
}

void ARAPC::HandleQuestCompleteCloseRequested(UQuestCompleteWdgt* Screen)
{
	if (Screen == QuestCompleteWidget)
	{
		CloseReportScreen();
	}
}

void ARAPC::HandleReportCloseRequested(UExpeditionReportWdgt* Screen)
{
	if (Screen == ReportWidget)
	{
		CloseReportScreen();
	}
}

// ---- 시스템 메뉴 (M3-2, 본문 T037) ----

bool ARAPC::OpenSystemMenu()
{
	if (!IsLocalController() || !SystemMenuClass || SystemMenuWidget || IsInputLocked()
		|| IsRuneChoiceOpen() || IsFacilityOpen() || IsReportOpen() || IsReplaceOpen())
	{
		return false;
	}

	USystemMenuWdgt* Screen = CreateWidget<USystemMenuWdgt>(this, SystemMenuClass);
	if (!Screen)
	{
		return false;
	}

	CloseMap();
	SystemMenuWidget = Screen;
	Screen->OnCloseRequested.AddUObject(this, &ARAPC::HandleSystemMenuCloseRequested);
	Screen->SetIsFocusable(true);
	Screen->AddToViewport(SystemMenuZOrder);
	if (SystemMenuWidget != Screen)
	{
		return false;
	}
	FocusScreen(Screen);
	if (bPauseWhileSystemMenu)
	{
		SetPause(true);
	}
	return true;
}

bool ARAPC::CloseSystemMenu()
{
	USystemMenuWdgt* Screen = SystemMenuWidget;
	if (!Screen)
	{
		return false;
	}

	SystemMenuWidget = nullptr;
	Screen->OnCloseRequested.RemoveAll(this);
	Screen->RemoveFromParent();
	if (bPauseWhileSystemMenu)
	{
		SetPause(false);
	}
	ApplyGameInputMode();
	return true;
}

void ARAPC::HandleSystemMenuCloseRequested(USystemMenuWdgt* Screen)
{
	if (Screen == SystemMenuWidget)
	{
		CloseSystemMenu();
	}
}

// ---- 연출 (M3-2) ----

void ARAPC::HandleCinematicStateChanged(bool bPlaying)
{
	if (!IsLocalController() || bCinematicPlaying == bPlaying)
	{
		return;
	}
	bCinematicPlaying = bPlaying;
	if (bPlaying)
	{
		CloseSystemMenu();
		CloseMap();
		HandleReplaceClosed();
	}
	SetHUDHidden(bPlaying);
}

void ARAPC::SetHUDHidden(bool bHide)
{
	TArray<UUserWidget*> Widgets;
	for (UUserWidget* HUDWidget : HUDWidgets)
	{
		Widgets.Add(HUDWidget);
	}
	Widgets.Add(QuickSlotBar);

	if (bHide)
	{
		SavedHUDVisibility.Reset();
		for (UUserWidget* Widget : Widgets)
		{
			if (Widget)
			{
				SavedHUDVisibility.Add(Widget, Widget->GetVisibility());
				Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		return;
	}
	for (UUserWidget* Widget : Widgets)
	{
		if (const ESlateVisibility* Saved = Widget ? SavedHUDVisibility.Find(Widget) : nullptr)
		{
			Widget->SetVisibility(*Saved);
		}
	}
	SavedHUDVisibility.Reset();
}

// ---- 정산 대기 지도 커서 (2026-12-03) ----

bool ARAPC::IsPendingMapCursorActive() const
{
	if (!bCursorWhilePendingMap)
	{
		return false;
	}
	const UGameInstance* GameInstance = GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	return Expedition && Expedition->HasPendingResult();
}

void ARAPC::HandleTownStateChangedForCursor()
{
	if (!IsLocalController())
	{
		return;
	}
	const bool bWant = IsPendingMapCursorActive();
	if (bWant != bPendingMapCursorShown)
	{
		bPendingMapCursorShown = bWant;
		if (bWant)
		{
			ApplyUIInputMode(nullptr);
		}
		else
		{
			ApplyGameInputMode();
		}
	}
}
