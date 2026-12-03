// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/PlayerChar.h"
#include "AbilitySystemComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Component/EquipmentComp.h"
#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Framework/RAPC.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "TimerManager.h"

APlayerChar::APlayerChar()
{
	RuneCombatComp = CreateDefaultSubobject<URuneCombatComp>(TEXT("RuneCombatComp"));
	InventoryComp = CreateDefaultSubobject<UInventoryComp>(TEXT("InventoryComp"));
	EquipmentComp = CreateDefaultSubobject<UEquipmentComp>(TEXT("EquipmentComp"));
	bShowDamageNumbers = false;

	// 공격(콤보) 중에는 제자리에서 휘두른다. 회피는 콤보를 취소하므로 바로 움직일 수 있다.
	MoveBlockedTags.AddTag(RATags::Ability_Combo);

	// Set size for player capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	// Facing is driven by ARAPC (mouse cursor), not by movement direction
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Create the camera boom component
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));

	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->TargetArmLength = 800.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false;

	// Create the camera component
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));

	TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCameraComponent->bUsePawnControlRotation = false;

	// Activate ticking in order to update the cursor every frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void APlayerChar::BeginPlay()
{
	Super::BeginPlay();

	// stub
}

void APlayerChar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

	UpdateImpactZoom();
}

void APlayerChar::PlayImpactZoom(float InZoomRatio, float InTime, float OutTime)
{
	if (!CameraBoom || InZoomRatio <= 0.f)
	{
		return;
	}

	if (ZoomStartTime < 0.0)
	{
		ZoomBaseArmLength = CameraBoom->TargetArmLength;
	}
	ZoomRatio = FMath::Clamp(InZoomRatio, 0.f, 0.9f);
	ZoomInTime = FMath::Max(InTime, 0.f);
	ZoomOutTime = FMath::Max(OutTime, 0.f);
	ZoomStartTime = FPlatformTime::Seconds();
	UpdateImpactZoom();
}

void APlayerChar::UpdateImpactZoom()
{
	if (ZoomStartTime < 0.0 || !CameraBoom)
	{
		return;
	}

	// 히트 스톱(전역 시간 배율) 중에도 같은 속도로 움직이도록 실제 시간으로 잰다.
	const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - ZoomStartTime);
	float Alpha = 0.f;
	if (Elapsed < ZoomInTime)
	{
		Alpha = FMath::InterpEaseOut(0.f, 1.f, Elapsed / ZoomInTime, 2.f);
	}
	else if (Elapsed < ZoomInTime + ZoomOutTime)
	{
		Alpha = FMath::InterpEaseInOut(1.f, 0.f, (Elapsed - ZoomInTime) / ZoomOutTime, 2.f);
	}
	else
	{
		CameraBoom->TargetArmLength = ZoomBaseArmLength;
		ZoomStartTime = -1.0;
		return;
	}
	CameraBoom->TargetArmLength = ZoomBaseArmLength * (1.f - ZoomRatio * Alpha);
}

// ============================================================================
// 구출 사망 (M2-6)
// ============================================================================

void APlayerChar::HandleDeath()
{
	Super::HandleDeath();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->CancelAllAbilities();
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	if (ARAPC* PlayerController = Cast<ARAPC>(GetController()))
	{
		PlayerController->HandlePawnDied();
	}
	OnPlayerDied();

	const float RescueDelay = GetDefault<UExpeditionDS>()->RescueDelay;
	FTimerManager& Timers = GetWorldTimerManager();
	if (RescueDelay > 0.f)
	{
		Timers.SetTimer(RescueTimerHandle, this, &APlayerChar::StartRescue, RescueDelay);
	}
	else
	{
		RescueTimerHandle = Timers.SetTimerForNextTick(this, &APlayerChar::StartRescue);
	}
}

void APlayerChar::StartRescue()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr)
	{
		Expedition->FinishExpedition(this, false);
	}
}
