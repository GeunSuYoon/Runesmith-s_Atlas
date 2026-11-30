#include "Level/DungeonReturnAct.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName ReturnColorParamName(TEXT("Color"));
}

ADungeonReturnAct::ADungeonReturnAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 계단과 같은 컴포넌트 기본값. 블루프린트에서 조정할 수 있다.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 2.f));
	Mesh->SetRelativeScale3D(FVector(3.f, 3.f, 0.04f));
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CubeFinder.Succeeded())
	{
		Mesh->SetStaticMesh(CubeFinder.Object);
	}
	if (MaterialFinder.Succeeded())
	{
		Mesh->SetMaterial(0, MaterialFinder.Object);
	}

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->SetupAttachment(Root);
	InteractSphere->InitSphereRadius(200.f);
	InteractSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractSphere->SetCollisionObjectType(ECC_WorldDynamic);
	InteractSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractSphere->SetGenerateOverlapEvents(true);
}

bool ADungeonReturnAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!IsValid(InstigatorPawn))
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorPawn);
	return !ASC || !ASC->HasMatchingGameplayTag(RATags::State_Dead);
}

void ADungeonReturnAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!IInteractIntf::Execute_CanInteract(this, InstigatorPawn))
	{
		return;
	}

	OnReturnRequested(InstigatorPawn);
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->FinishExpedition(InstigatorPawn, true);
		}
	}
}

void ADungeonReturnAct::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(ReturnColorParamName, ReturnColor);
	}
}

FText ADungeonReturnAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	return InteractLabel;
}
