#include "Item/LootDropAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ALootDropAct::ALootDropAct()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	SetRootComponent(PickupSphere);
	PickupSphere->InitSphereRadius(PickupRadius);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->SetGenerateOverlapEvents(true);
	PickupSphere->SetCanEverAffectNavigation(false);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(PickupSphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetRelativeScale3D(FVector(0.2));
	Mesh->SetRelativeLocation(FVector(0.0, 0.0, 10.0));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Sphere.Succeeded())
	{
		Mesh->SetStaticMesh(Sphere.Object);
	}
	if (Material.Succeeded())
	{
		Mesh->SetMaterial(0, Material.Object);
	}
}

void ALootDropAct::InitializeDrop(FPrimaryAssetId InItemId, int32 InCount)
{
	ItemId = InItemId;
	Count = InCount;
	OnDropInitialized();
}

void ALootDropAct::BeginPlay()
{
	Super::BeginPlay();

	PickupSphere->SetSphereRadius(PickupRadius);
	Mesh->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(DropColor.R, DropColor.G, DropColor.B));
}

// 획득 본문: T019

void ALootDropAct::SetCount(int32 NewCount)
{
	Count = NewCount;
}

void ALootDropAct::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
}

bool ALootDropAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return false;
}

void ALootDropAct::Interact_Implementation(APawn* InstigatorPawn)
{
}
