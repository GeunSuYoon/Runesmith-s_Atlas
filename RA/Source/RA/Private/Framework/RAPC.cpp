#include "Framework/RAPC.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GAS/RAGameplayTags.h"
#include "InputActionValue.h"
#include "RA.h"

ARAPC::ARAPC()
{
	bShowMouseCursor = false;
}

void ARAPC::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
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
}

void ARAPC::OnMove(const FInputActionValue& Value)
{
	APawn* ControlledPawn = GetPawn();
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!ControlledPawn || Axis.IsNearlyZero())
	{
		return;
	}

	const float CameraYaw = PlayerCameraManager ? PlayerCameraManager->GetCameraRotation().Yaw : GetControlRotation().Yaw;
	const FRotator YawRotation(0.f, CameraYaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	ControlledPawn->AddMovementInput(Forward, Axis.Y);
	ControlledPawn->AddMovementInput(Right, Axis.X);
}

void ARAPC::OnDodge()
{
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn()))
	{
		ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(RATags::Ability_Dodge));
	}
}

void ARAPC::OnAttack()
{
	APawn* ControlledPawn = GetPawn();
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledPawn);
	if (!ASC)
	{
		return;
	}

	// 콤보가 이미 진행 중이면 다음 타를 예약하고, 아니면 새로 시작한다.
	if (ASC->HasMatchingGameplayTag(RATags::Ability_Combo))
	{
		FGameplayEventData Payload;
		Payload.EventTag = RATags::Event_Input_Attack;
		Payload.Instigator = ControlledPawn;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(ControlledPawn, RATags::Event_Input_Attack, Payload);
		return;
	}

	ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(RATags::Ability_Combo));
}
