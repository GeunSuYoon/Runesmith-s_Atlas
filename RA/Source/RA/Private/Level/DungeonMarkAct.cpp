#include "Level/DungeonMarkAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Subsystem/DungeonSubsys.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName MarkColorParamName(TEXT("Color"));
}

ADungeonMarkAct::ADungeonMarkAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 초깃값. 블루프린트 기본값에서 바꾼다. 액터 위치는 바닥에서 SpawnHeight(기본 100)만큼 떠 있으므로 메시를 내려 바닥에 세운다.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -25.f));
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.5f));
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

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
	InteractSphere->SetCollisionProfileName(TEXT("Trigger"));
	InteractSphere->SetGenerateOverlapEvents(true);
}

void ADungeonMarkAct::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* Material = Mesh->GetMaterial(0))
	{
		MeshMaterial = Mesh->CreateDynamicMaterialInstance(0, Material);
	}
	ApplyColor();
}

void ADungeonMarkAct::InitializeMark(FIntPoint InCoord, FName InMarkRowName)
{
	Coord = InCoord;
	MarkRowName = InMarkRowName;

	const UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	bSurveyed = DungeonSubsys && DungeonSubsys->IsMarkSurveyed(Coord);
	ApplyColor();
}

FText ADungeonMarkAct::GetMarkDisplayName() const
{
	const UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	const FDungeonMarkRow* Row = DungeonSubsys ? DungeonSubsys->FindMarkRow(MarkRowName) : nullptr;
	return (Row && !Row->DisplayName.IsEmpty()) ? Row->DisplayName : FText::FromName(MarkRowName);
}

bool ADungeonMarkAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return !bSurveyed && !MarkRowName.IsNone();
}

void ADungeonMarkAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (bSurveyed)
	{
		return;
	}

	UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys || !DungeonSubsys->SurveyMark(Coord))
	{
		return;
	}

	bSurveyed = true;
	ApplyColor();
	OnSurveyed();
}

void ADungeonMarkAct::ApplyColor()
{
	if (MeshMaterial)
	{
		MeshMaterial->SetVectorParameterValue(MarkColorParamName, bSurveyed ? SurveyedColor : UnsurveyedColor);
	}
}

FText ADungeonMarkAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	const UDungeonSubsys* Dungeon = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	const FDungeonMarkRow* Row = Dungeon ? Dungeon->FindMarkRow(MarkRowName) : nullptr;
	return Row ? Row->DisplayName : FText::FromName(MarkRowName);
}
