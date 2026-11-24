#include "Level/DungeonModuleAct.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName ColorParamName(TEXT("Color"));
	constexpr float CubeMeshSize = 100.f;
}

ADungeonModuleAct::ADungeonModuleAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 초깃값. 블루프린트 기본값에서 바꾼다.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CubeFinder.Succeeded())
	{
		FloorMesh = CubeFinder.Object;
		WallMesh = CubeFinder.Object;
	}
	if (MaterialFinder.Succeeded())
	{
		BaseMaterial = MaterialFinder.Object;
	}

	FloorColors.Add(EDungeonCellRole::Entrance, FLinearColor(0.15f, 0.45f, 0.2f));
	FloorColors.Add(EDungeonCellRole::Corridor, FLinearColor(0.35f, 0.32f, 0.3f));
	FloorColors.Add(EDungeonCellRole::Chamber, FLinearColor(0.45f, 0.38f, 0.25f));
	FloorColors.Add(EDungeonCellRole::Required, FLinearColor(0.2f, 0.3f, 0.6f));
	FloorColors.Add(EDungeonCellRole::Exit, FLinearColor(0.35f, 0.2f, 0.45f));
}

void ADungeonModuleAct::BuildModule(const FDungeonCell& InCell, float InCellSize, bool bFillCrackedWalls)
{
	Cell = InCell;
	CellSize = InCellSize;

	const FLinearColor* FloorColor = FloorColors.Find(Cell.Role);
	AddBox(FloorMesh, FVector(0.f, 0.f, -FloorThickness * 0.5f), FVector(CellSize, CellSize, FloorThickness), FloorColor ? *FloorColor : FLinearColor::Gray);

	for (int32 DirIndex = 0; DirIndex < 4; ++DirIndex)
	{
		BuildSide((EDungeonDir)DirIndex, bFillCrackedWalls);
	}

	OnModuleBuilt();
}

void ADungeonModuleAct::BuildSide(EDungeonDir Dir, bool bFillCrackedWalls)
{
	const EDungeonEdge Edge = Cell.GetEdge(Dir);
	const float Half = CellSize * 0.5f;
	const float Gap = FMath::Clamp(PassageWidth, 0.f, CellSize);
	const float WallZ = WallHeight * 0.5f;

	// 변 방향 단위 벡터(Normal)와 변을 따라가는 축(Along)
	const FIntPoint Offset = FDungeonLayout::DirOffset(Dir);
	const FVector Normal((float)Offset.X, (float)Offset.Y, 0.f);
	const FVector Along(FMath::Abs(Normal.Y), FMath::Abs(Normal.X), 0.f);
	const FVector SideCenter = Normal * (Half - WallThickness * 0.5f) + FVector(0.f, 0.f, WallZ);

	auto MakeSize = [&](float Length)
	{
		return Along * Length + FVector(FMath::Abs(Normal.X), FMath::Abs(Normal.Y), 0.f) * WallThickness + FVector(0.f, 0.f, WallHeight);
	};

	if (Edge == EDungeonEdge::Wall || Gap <= 0.f)
	{
		AddBox(WallMesh, SideCenter, MakeSize(CellSize), WallColor);
		return;
	}

	// 가운데를 비운 양쪽 벽
	const float SegmentLength = (CellSize - Gap) * 0.5f;
	if (SegmentLength > 0.f)
	{
		const float SegmentOffset = (Gap + SegmentLength) * 0.5f;
		AddBox(WallMesh, SideCenter + Along * SegmentOffset, MakeSize(SegmentLength), WallColor);
		AddBox(WallMesh, SideCenter - Along * SegmentOffset, MakeSize(SegmentLength), WallColor);
	}

	if (Edge == EDungeonEdge::CrackedWall && bFillCrackedWalls)
	{
		AddBox(WallMesh, SideCenter, MakeSize(Gap), CrackedWallColor);
	}
}

UStaticMeshComponent* ADungeonModuleAct::AddBox(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(this);
	MeshComp->SetupAttachment(Root);
	MeshComp->SetStaticMesh(Mesh);
	MeshComp->SetRelativeLocation(Center);
	MeshComp->SetRelativeScale3D(Size / CubeMeshSize);
	MeshComp->RegisterComponent();
	AddInstanceComponent(MeshComp);

	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMaterial, MeshComp);
		Mid->SetVectorParameterValue(ColorParamName, Color);
		MeshComp->SetMaterial(0, Mid);
	}
	return MeshComp;
}
