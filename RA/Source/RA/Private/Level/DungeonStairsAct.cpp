#include "Level/DungeonStairsAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Subsystem/DungeonSubsys.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName StairsColorParamName(TEXT("Color"));
}

ADungeonStairsAct::ADungeonStairsAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 초깃값. 블루프린트 기본값에서 바꾼다. 액터 위치 = 칸 중심 바닥 윗면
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
	InteractSphere->SetCollisionProfileName(TEXT("Trigger"));
	InteractSphere->SetGenerateOverlapEvents(true);
}

void ADungeonStairsAct::BeginPlay()
{
	Super::BeginPlay();
	ApplyColor();
}

void ADungeonStairsAct::InitializeStairs(bool bInDown, int32 InTargetFloor)
{
	bDown = bInDown;
	TargetFloor = InTargetFloor;
	ApplyColor();
	OnStairsInitialized();
}

bool ADungeonStairsAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return TargetFloor != INDEX_NONE;
}

void ADungeonStairsAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr)
	{
		DungeonSubsys->RequestFloorChange(TargetFloor);
	}
}

void ADungeonStairsAct::ApplyColor()
{
	UMaterialInterface* Material = Mesh->GetMaterial(0);
	if (!Material)
	{
		return;
	}
	UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Material);
	if (!Mid)
	{
		Mid = Mesh->CreateDynamicMaterialInstance(0, Material);
	}
	if (Mid)
	{
		Mid->SetVectorParameterValue(StairsColorParamName, bDown ? DownColor : UpColor);
	}
}

FText ADungeonStairsAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	return bDown ? DownLabel : UpLabel;
}

FTransform ADungeonStairsAct::GetArrivalTransform() const
{
	const FTransform& Actor = GetActorTransform();
	const FVector Location = Actor.TransformPosition(ArrivalOffset);
	const FRotator Rotation(0.f, Actor.Rotator().Yaw + ArrivalYaw, 0.f);
	return FTransform(Rotation, Location);
}
