#include "Level/DungeonDoorAct.h"
#include "Subsystem/ObjectPoolSubsys.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName DoorColorParamName(TEXT("Color"));
	constexpr float DoorCubeMeshSize = 100.f;
}

ADungeonDoorAct::ADungeonDoorAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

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
}

void ADungeonDoorAct::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 바닥 높이에 세운다. 메시는 100cm 큐브 기준.
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, DoorSize.Z * 0.5f));
	Mesh->SetRelativeScale3D(DoorSize / DoorCubeMeshSize);
}

void ADungeonDoorAct::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* Material = Mesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* Mid = Mesh->CreateDynamicMaterialInstance(0, Material))
		{
			Mid->SetVectorParameterValue(DoorColorParamName, DoorColor);
		}
	}
}

void ADungeonDoorAct::InitializeDoor(FIntPoint InCoord, EDungeonDir InDir)
{
	Coord = InCoord;
	Dir = InDir;
}

void ADungeonDoorAct::OpenDoor()
{
	OnDoorOpened();
	UObjectPoolSubsys::ReleaseOrDestroy(this);
}
