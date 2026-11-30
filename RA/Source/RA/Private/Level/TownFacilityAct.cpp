#include "Level/TownFacilityAct.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/DataAsset.h"
#include "Engine/StaticMesh.h"
#include "Framework/RAPC.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Widget/TownFacilityWdgt.h"
#include "Widget/WorldLabelWdgt.h"

ATownFacilityAct::ATownFacilityAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	Mesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 2.f));
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CylinderFinder.Succeeded())
	{
		Mesh->SetStaticMesh(CylinderFinder.Object);
	}
	if (MaterialFinder.Succeeded())
	{
		Mesh->SetMaterial(0, MaterialFinder.Object);
	}

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->SetupAttachment(Root);
	InteractSphere->InitSphereRadius(250.f);
	InteractSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractSphere->SetCollisionObjectType(ECC_WorldDynamic);
	InteractSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractSphere->SetGenerateOverlapEvents(true);

	NameplateWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("NameplateWidget"));
	NameplateWidget->SetupAttachment(Root);
	NameplateWidget->SetRelativeLocation(FVector(0.f, 0.f, 280.f));
	NameplateWidget->SetWidgetSpace(EWidgetSpace::Screen);
	NameplateWidget->SetDrawAtDesiredSize(true);
	NameplateWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATownFacilityAct::BeginPlay()
{
	Super::BeginPlay();
	if (UWorldLabelWdgt* Label = Cast<UWorldLabelWdgt>(NameplateWidget->GetUserWidgetObject()))
	{
		Label->SetLabel(FacilityName);
	}
}

bool ATownFacilityAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!IsValid(InstigatorPawn) || !ScreenClass)
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorPawn);
	return !ASC || !ASC->HasMatchingGameplayTag(RATags::State_Dead);
}

void ATownFacilityAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!IInteractIntf::Execute_CanInteract(this, InstigatorPawn))
	{
		return;
	}

	ARAPC* PC = Cast<ARAPC>(InstigatorPawn->GetController());
	if (PC && PC->OpenFacilityScreen(this))
	{
		OnFacilityOpened(InstigatorPawn);
	}
}

FText ATownFacilityAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	return FacilityName;
}
