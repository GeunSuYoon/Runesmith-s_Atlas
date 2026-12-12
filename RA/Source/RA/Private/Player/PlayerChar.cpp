// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/PlayerChar.h"
#include "AbilitySystemComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Component/EquipmentComp.h"
#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Component/RetargetMeshComp.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Data/ExpeditionDS.h"
#include "Data/WeaponDefinitionDA.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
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

	// 겉모습 메시: 메시를 넣으면 캐릭터 메시의 포즈를 따라 한다(BP에서 지정).
	RetargetMesh = CreateDefaultSubobject<URetargetMeshComp>(TEXT("RetargetMesh"));
	RetargetMesh->SetupAttachment(GetMesh());

	// 손에 드는 무기 메시. 무기 데이터에 따라 둘 중 하나만 채운다.
	WeaponStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponStaticMesh"));
	WeaponStaticMesh->SetupAttachment(GetMesh());
	WeaponStaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponStaticMesh->SetGenerateOverlapEvents(false);
	WeaponStaticMesh->SetCanEverAffectNavigation(false);

	WeaponSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponSkeletalMesh"));
	WeaponSkeletalMesh->SetupAttachment(GetMesh());
	WeaponSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponSkeletalMesh->SetGenerateOverlapEvents(false);
	WeaponSkeletalMesh->SetCanEverAffectNavigation(false);

	// 공격(콤보) 중에는 제자리에서 휘두른다. 회피는 콤보를 취소하므로 바로 움직일 수 있다.
	MoveBlockedTags.AddTag(RATags::Ability_Combo);

	// Set size for player capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// 캐릭터는 카메라(컨트롤러) 방향으로 돌지 않고 이동 방향을 본다. 공격 방향은 ARAPC가 카메라 Yaw로 돌린다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// 3인칭 카메라 붐: 컨트롤러 회전을 따른다. 수치는 BP 기본값에서 조정한다.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));

	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(false);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bInheritPitch = true;
	CameraBoom->bInheritYaw = true;
	CameraBoom->bInheritRoll = false;
	CameraBoom->TargetArmLength = 450.f;
	CameraBoom->SetRelativeRotation(FRotator::ZeroRotator);
	CameraBoom->TargetOffset = FVector(0.f, 0.f, 90.f);
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 0.f);
	// 벽에 닿으면 카메라를 캐릭터 쪽으로 당긴다(2026-12-03 사용자 요청: 벽 숨기기 대신 스프링 암 충돌).
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.f;
	CameraBoom->ProbeChannel = ECC_Camera;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;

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

	bDefaultOrientToMovement = GetCharacterMovement()->bOrientRotationToMovement;
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->RegisterGameplayTagEvent(RATags::State_AimLocked, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &APlayerChar::HandleAimLockedChanged);
		HandleAimLockedChanged(RATags::State_AimLocked, ASC->GetTagCount(RATags::State_AimLocked));
	}

	RefreshWeaponVisual();
}

void APlayerChar::OnEquippedWeaponChanged()
{
	Super::OnEquippedWeaponChanged();
	RefreshWeaponVisual();
}

void APlayerChar::RefreshWeaponVisual()
{
	if (!WeaponStaticMesh || !WeaponSkeletalMesh)
	{
		return;
	}

	const UWeaponDefinitionDA* Weapon = GetEquippedWeapon();
	USkeletalMesh* SkeletalAsset = Weapon ? Weapon->SkeletalMesh.LoadSynchronous() : nullptr;
	UStaticMesh* StaticAsset = (Weapon && !SkeletalAsset) ? Weapon->Mesh.LoadSynchronous() : nullptr;

	WeaponSkeletalMesh->SetSkeletalMesh(SkeletalAsset);
	WeaponSkeletalMesh->SetVisibility(SkeletalAsset != nullptr);
	WeaponStaticMesh->SetStaticMesh(StaticAsset);
	WeaponStaticMesh->SetVisibility(StaticAsset != nullptr);

	USceneComponent* Active = SkeletalAsset ? static_cast<USceneComponent*>(WeaponSkeletalMesh) : (StaticAsset ? static_cast<USceneComponent*>(WeaponStaticMesh) : nullptr);
	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (!Active || !BodyMesh)
	{
		return;
	}

	const FName Socket = Weapon->AttachSocketName.IsNone() ? DefaultWeaponSocket : Weapon->AttachSocketName;

	// 겉모습 메시가 켜져 있으면 대응하는 손 뼈에 같은 방향으로 붙인다.
	FName VisualBone;
	FTransform VisualOffset;
	if (RetargetMesh && RetargetMesh->GetRetargetedAttach(Socket, VisualBone, VisualOffset))
	{
		Active->AttachToComponent(RetargetMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, VisualBone);
		Active->SetRelativeTransform(Weapon->AttachOffset * VisualOffset);
		return;
	}

	if (!Socket.IsNone() && !BodyMesh->DoesSocketExist(Socket))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Weapon] %s: socket or bone '%s' not found on %s, weapon attached to mesh origin"),
			*GetName(), *Socket.ToString(), *GetNameSafe(BodyMesh->GetSkeletalMeshAsset()));
	}
	Active->AttachToComponent(BodyMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	Active->SetRelativeTransform(Weapon->AttachOffset);
}

void APlayerChar::HandleAimLockedChanged(const FGameplayTag Tag, int32 NewCount)
{
	// 공격 중(방향 고정)에는 이동 입력이 남아 있어도 그쪽으로 돌지 않는다.
	GetCharacterMovement()->bOrientRotationToMovement = bDefaultOrientToMovement && NewCount <= 0;
}

void APlayerChar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

	UpdateImpactZoom();
	UpdateCameraOccluders();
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

// ============================================================================
// 카메라를 가리는 벽 숨기기 (2026-12-03)
// ============================================================================

void APlayerChar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreAllOccluders();
	Super::EndPlay(EndPlayReason);
}

void APlayerChar::RestoreAllOccluders()
{
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : HiddenOccluders)
	{
		if (UPrimitiveComponent* Comp = Weak.Get())
		{
			Comp->SetHiddenInGame(false);
		}
	}
	HiddenOccluders.Reset();
}

void APlayerChar::UpdateCameraOccluders()
{
	if (!bHideCameraOccluders || !IsLocallyControlled() || !TopDownCameraComponent || !CameraBoom)
	{
		if (HiddenOccluders.Num() > 0)
		{
			RestoreAllOccluders();
		}
		return;
	}

	UWorld* World = GetWorld();
	const FVector Start = TopDownCameraComponent->GetComponentLocation();
	const FVector End = GetActorLocation() + CameraBoom->TargetOffset;

	TSet<TWeakObjectPtr<UPrimitiveComponent>> Occluders;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraOcclusion), false, this);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(OccluderTraceRadius);
	for (int32 Step = 0; Step < MaxOccluders; ++Step)
	{
		FHitResult Hit;
		if (!World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, OccluderTraceChannel, Shape, Params))
		{
			break;
		}
		UPrimitiveComponent* Comp = Hit.GetComponent();
		if (!Comp)
		{
			break;
		}
		Params.AddIgnoredComponent(Comp);
		const AActor* CompOwner = Comp->GetOwner();
		if (CompOwner && CompOwner->IsA<APawn>())
		{
			continue;
		}
		// 바닥·천장은 숨기지 않는다 (카메라 안쪽에서 시작한 겹침은 벽으로 본다).
		if (!Hit.bStartPenetrating && FMath::Abs(Hit.ImpactNormal.Z) > OccluderMaxNormalZ)
		{
			continue;
		}
		if (HiddenOccluders.Contains(Comp) || !Comp->bHiddenInGame)
		{
			Occluders.Add(Comp);
		}
	}

	// 더 이상 가리지 않는 것은 되돌리고, 새로 가린 것은 숨긴다.
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : HiddenOccluders)
	{
		UPrimitiveComponent* Comp = Weak.Get();
		if (Comp && !Occluders.Contains(Weak))
		{
			Comp->SetHiddenInGame(false);
		}
	}
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : Occluders)
	{
		if (UPrimitiveComponent* Comp = Weak.Get())
		{
			Comp->SetHiddenInGame(true);
		}
	}
	HiddenOccluders = MoveTemp(Occluders);
}
