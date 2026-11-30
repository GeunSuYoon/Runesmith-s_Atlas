#include "Item/LootDropAct.h"

#include "Component/InventoryComp.h"
#include "Data/ItemDefinitionDA.h"
#include "GameFramework/Pawn.h"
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

void ALootDropAct::SetCount(int32 NewCount)
{
	if (IsActorBeingDestroyed())
	{
		return;
	}
	Count = NewCount;
	if (Count <= 0)
	{
		Destroy();
	}
}

bool ALootDropAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return !IsActorBeingDestroyed() && Count > 0 && IsValid(InstigatorPawn)
		&& InstigatorPawn->FindComponentByClass<UInventoryComp>() != nullptr;
}

void ALootDropAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!IsActorBeingDestroyed() && Count > 0 && IsValid(InstigatorPawn))
	{
		if (UInventoryComp* Inventory = InstigatorPawn->FindComponentByClass<UInventoryComp>())
		{
			Inventory->TryPickup(this);
		}
	}
}

FText ALootDropAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(ItemId);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Item"), Definition ? Definition->DisplayName : FText::FromName(ItemId.PrimaryAssetName));
	Args.Add(TEXT("Count"), FText::AsNumber(Count));
	return FText::Format(InteractLabelFormat, Args);
}
