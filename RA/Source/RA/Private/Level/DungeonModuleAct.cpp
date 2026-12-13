#include "Level/DungeonModuleAct.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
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
	BeginReuse();
	BuildCellContents(bFillCrackedWalls, false);
	HideUnusedComponents();
	OnModuleBuilt();
}

void ADungeonModuleAct::BuildCellContents(bool bFillCrackedWalls, bool bInWarmupAllProps)
{
	bWarmupAllProps = bInWarmupAllProps;

	const FLinearColor* FloorColor = FloorColors.Find(Cell.Role);
	AddBox(FloorMesh, FVector(0.f, 0.f, -FloorThickness * 0.5f), FVector(CellSize, CellSize, FloorThickness), FloorColor ? *FloorColor : FLinearColor::Gray, FloorMaterial);

	for (int32 DirIndex = 0; DirIndex < 4; ++DirIndex)
	{
		BuildSide((EDungeonDir)DirIndex, bFillCrackedWalls);
	}

	if (bBuildCeiling)
	{
		UStaticMeshComponent* Ceiling = AddBox(WallMesh, FVector(0.f, 0.f, WallHeight + CeilingThickness * 0.5f), FVector(CellSize, CellSize, CeilingThickness), WallColor, CeilingMaterial ? CeilingMaterial.Get() : WallMaterial.Get());
		if (Ceiling)
		{
			Ceiling->SetCastShadow(bCeilingCastShadow);
			Ceiling->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Ceiling->SetCanEverAffectNavigation(false);
		}
	}

	BuildProps();
	bWarmupAllProps = false;
}

void ADungeonModuleAct::OnPoolWarmup_Implementation()
{
	// 가장 많은 컴포넌트가 필요한 두 모양을 한 번씩 지어 컴포넌트를 미리 만든다:
	// 네 변이 막힌 칸(벽 장식 최대) + 네 변이 금 간 벽인 칸(벽 조각 최대). 꺼낼 때 BuildModule이 다시 쓴다.
	const float WarmupCellSize = CellSize > 0.f ? CellSize : 1600.f;
	FDungeonCell WarmupCell;
	WarmupCell.Role = EDungeonCellRole::Chamber;
	WarmupCell.Edges.Init(EDungeonEdge::Wall, 4);
	Cell = WarmupCell;
	CellSize = WarmupCellSize;
	BeginReuse();
	BuildCellContents(true, true);

	WarmupCell.Edges.Init(EDungeonEdge::CrackedWall, 4);
	Cell = WarmupCell;
	BeginReuse();
	BuildCellContents(true, false);

	// 두 번 다 쓴 컴포넌트는 남기고, 웜업이 끝나면 모두 숨긴다(OnPoolReleased).
	BeginReuse();
	HideUnusedComponents();
}

void ADungeonModuleAct::OnPoolReleased_Implementation()
{
	BeginReuse();
	HideUnusedComponents();
}

void ADungeonModuleAct::BeginReuse()
{
	UsedBoxes = 0;
	UsedPropMeshes = 0;
	UsedEffects = 0;
	UsedLights = 0;
}

void ADungeonModuleAct::HideUnusedComponents()
{
	for (int32 Index = UsedBoxes; Index < BoxComponents.Num(); ++Index)
	{
		if (UStaticMeshComponent* Comp = BoxComponents[Index])
		{
			Comp->SetVisibility(false);
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	for (int32 Index = UsedPropMeshes; Index < PropMeshComponents.Num(); ++Index)
	{
		if (UStaticMeshComponent* Comp = PropMeshComponents[Index])
		{
			Comp->SetVisibility(false);
		}
	}
	for (int32 Index = UsedEffects; Index < EffectComponents.Num(); ++Index)
	{
		if (UNiagaraComponent* Comp = EffectComponents[Index])
		{
			Comp->Deactivate();
			Comp->SetVisibility(false);
		}
	}
	for (int32 Index = UsedLights; Index < LightComponents.Num(); ++Index)
	{
		if (UPointLightComponent* Comp = LightComponents[Index])
		{
			Comp->SetVisibility(false);
		}
	}
}

UStaticMeshComponent* ADungeonModuleAct::TakeMeshComponent(TArray<TObjectPtr<UStaticMeshComponent>>& Pool, int32& Used)
{
	if (Pool.IsValidIndex(Used) && Pool[Used])
	{
		UStaticMeshComponent* Comp = Pool[Used++];
		Comp->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
		Comp->SetVisibility(true);
		return Comp;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	AddInstanceComponent(Comp);
	Pool.SetNum(FMath::Max(Pool.Num(), Used + 1));
	Pool[Used++] = Comp;
	return Comp;
}

UNiagaraComponent* ADungeonModuleAct::TakeEffectComponent()
{
	if (EffectComponents.IsValidIndex(UsedEffects) && EffectComponents[UsedEffects])
	{
		UNiagaraComponent* Comp = EffectComponents[UsedEffects++];
		Comp->SetVisibility(true);
		return Comp;
	}
	UNiagaraComponent* Comp = NewObject<UNiagaraComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->SetAutoActivate(false);
	Comp->RegisterComponent();
	AddInstanceComponent(Comp);
	EffectComponents.SetNum(FMath::Max(EffectComponents.Num(), UsedEffects + 1));
	EffectComponents[UsedEffects++] = Comp;
	return Comp;
}

UPointLightComponent* ADungeonModuleAct::TakeLightComponent()
{
	if (LightComponents.IsValidIndex(UsedLights) && LightComponents[UsedLights])
	{
		UPointLightComponent* Comp = LightComponents[UsedLights++];
		Comp->SetVisibility(true);
		return Comp;
	}
	UPointLightComponent* Comp = NewObject<UPointLightComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->SetCastShadows(false);
	Comp->RegisterComponent();
	AddInstanceComponent(Comp);
	LightComponents.SetNum(FMath::Max(LightComponents.Num(), UsedLights + 1));
	LightComponents[UsedLights++] = Comp;
	return Comp;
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
		AddBox(WallMesh, SideCenter, MakeSize(CellSize), WallColor, WallMaterial);
		return;
	}

	// 가운데를 비운 양쪽 벽
	const float SegmentLength = (CellSize - Gap) * 0.5f;
	if (SegmentLength > 0.f)
	{
		const float SegmentOffset = (Gap + SegmentLength) * 0.5f;
		AddBox(WallMesh, SideCenter + Along * SegmentOffset, MakeSize(SegmentLength), WallColor, WallMaterial);
		AddBox(WallMesh, SideCenter - Along * SegmentOffset, MakeSize(SegmentLength), WallColor, WallMaterial);
	}

	if (Edge == EDungeonEdge::CrackedWall && bFillCrackedWalls)
	{
		AddBox(WallMesh, SideCenter, MakeSize(Gap), CrackedWallColor);
	}
}

UStaticMeshComponent* ADungeonModuleAct::AddBox(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color, UMaterialInterface* OverrideMaterial)
{
	if (!Mesh)
	{
		return nullptr;
	}

	// 다시 쓰는 컴포넌트는 지난 쓰임새(천장 등)의 설정을 처음 값으로 되돌린다.
	static const FName DefaultProfile = GetDefault<UStaticMeshComponent>()->GetCollisionProfileName();
	UStaticMeshComponent* MeshComp = TakeMeshComponent(BoxComponents, UsedBoxes);
	MeshComp->SetStaticMesh(Mesh);
	MeshComp->SetRelativeLocationAndRotation(Center, FRotator::ZeroRotator);
	MeshComp->SetRelativeScale3D(Size / CubeMeshSize);
	MeshComp->SetCollisionProfileName(DefaultProfile);
	MeshComp->SetCastShadow(true);
	MeshComp->SetCanEverAffectNavigation(true);

	if (OverrideMaterial)
	{
		MeshComp->SetMaterial(0, OverrideMaterial);
	}
	else if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(MeshComp->GetMaterial(0));
		if (!Mid || Mid->Parent != BaseMaterial)
		{
			Mid = UMaterialInstanceDynamic::Create(BaseMaterial, MeshComp);
			MeshComp->SetMaterial(0, Mid);
		}
		Mid->SetVectorParameterValue(ColorParamName, Color);
	}
	return MeshComp;
}

void ADungeonModuleAct::BuildProps()
{
	if (Props.IsEmpty() || CellSize <= 0.f)
	{
		return;
	}

	// 칸 좌표로 정한 난수: 같은 칸은 다시 지어도 같은 장식이다(지형·적 난수열과 분리된 보기 전용)
	FRandomStream Stream(HashCombine(GetTypeHash(Cell.Coord), GetTypeHash(PropSeedSalt)));
	const float Half = CellSize * 0.5f;

	TArray<EDungeonDir> WallDirs;
	for (int32 DirIndex = 0; DirIndex < 4; ++DirIndex)
	{
		if (Cell.GetEdge((EDungeonDir)DirIndex) == EDungeonEdge::Wall)
		{
			WallDirs.Add((EDungeonDir)DirIndex);
		}
	}

	for (const FDungeonModuleProp& Prop : Props)
	{
		if (!Prop.Mesh && !Prop.Effect && Prop.LightIntensity <= 0.f)
		{
			continue;
		}
		if (!bWarmupAllProps && !Prop.Roles.IsEmpty() && !Prop.Roles.Contains(Cell.Role))
		{
			continue;
		}
		if (Stream.FRand() > Prop.Chance && !bWarmupAllProps)
		{
			continue;
		}

		const int32 RandomCount = Stream.RandRange(FMath::Min(Prop.MinCount, Prop.MaxCount), FMath::Max(Prop.MinCount, Prop.MaxCount));
		const int32 Count = bWarmupAllProps ? FMath::Max(Prop.MinCount, Prop.MaxCount) : RandomCount;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FVector Location = FVector::ZeroVector;
			FRotator Facing = FRotator::ZeroRotator;

			if (Prop.Placement == EDungeonPropPlacement::Center)
			{
				Location = Prop.Offset;
			}
			else if (Prop.Placement == EDungeonPropPlacement::Corner)
			{
				const float SignX = Stream.FRand() < 0.5f ? -1.f : 1.f;
				const float SignY = Stream.FRand() < 0.5f ? -1.f : 1.f;
				const float Inner = FMath::Max(Half - WallThickness - PropEdgeInset, 0.f);
				Location = FVector(SignX * Inner, SignY * Inner, 0.f) + Prop.Offset;
				Facing = FVector(-SignX, -SignY, 0.f).Rotation();
			}
			else
			{
				// 벽을 따라 놓는 장식은 막힌 벽에만 둔다(통로 입구를 가리지 않게)
				if (WallDirs.IsEmpty())
				{
					break;
				}
				const EDungeonDir Dir = WallDirs[Stream.RandRange(0, WallDirs.Num() - 1)];
				const FIntPoint DirOffset = FDungeonLayout::DirOffset(Dir);
				const FVector Normal((float)DirOffset.X, (float)DirOffset.Y, 0.f);
				const FVector Along(-Normal.Y, Normal.X, 0.f);
				const float AlongRange = FMath::Max(Half - WallThickness - PropEdgeInset, 0.f);

				float Inset = WallThickness + Prop.Offset.X;
				float AlongValue = Stream.FRandRange(-AlongRange, AlongRange);
				if (Prop.Placement == EDungeonPropPlacement::WallSide)
				{
					AlongValue *= WallPropSpread;
				}
				else
				{
					Inset += PropEdgeInset * Stream.FRandRange(0.5f, 1.5f);
				}

				Location = Normal * (Half - Inset) + Along * (AlongValue + Prop.Offset.Y) + FVector(0.f, 0.f, Prop.Offset.Z);
				Facing = (-Normal).Rotation();
			}

			FRotator Rotation = Facing + Prop.Rotation;
			if (Prop.bRandomYaw)
			{
				Rotation.Yaw += Stream.FRandRange(0.f, 360.f);
			}
			const float Scale = Stream.FRandRange(FMath::Min(Prop.ScaleMin, Prop.ScaleMax), FMath::Max(Prop.ScaleMin, Prop.ScaleMax));
			SpawnProp(Prop, Location, Rotation, Scale);
		}
	}
}

void ADungeonModuleAct::SpawnProp(const FDungeonModuleProp& Prop, const FVector& Location, const FRotator& Rotation, float Scale)
{
	USceneComponent* Anchor = Root;
	if (Prop.Mesh)
	{
		UStaticMeshComponent* MeshComp = TakeMeshComponent(PropMeshComponents, UsedPropMeshes);
		MeshComp->SetStaticMesh(Prop.Mesh);
		MeshComp->SetRelativeLocationAndRotation(Location, Rotation);
		MeshComp->SetRelativeScale3D(FVector(Scale));
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComp->SetCanEverAffectNavigation(false);
		Anchor = MeshComp;
	}

	// 메시가 없으면 자리 변환을 직접 쓴다
	const FTransform PropTransform(Rotation, Location, FVector(Scale));
	auto PlaceChild = [&](USceneComponent* Child, const FVector& LocalOffset)
	{
		Child->AttachToComponent(Anchor, FAttachmentTransformRules::KeepRelativeTransform);
		if (Anchor == Root)
		{
			Child->SetRelativeLocationAndRotation(PropTransform.TransformPosition(LocalOffset), Rotation);
		}
		else
		{
			Child->SetRelativeLocationAndRotation(LocalOffset, FRotator::ZeroRotator);
		}
	};

	if (Prop.Effect)
	{
		UNiagaraComponent* EffectComp = TakeEffectComponent();
		if (EffectComp->GetAsset() != Prop.Effect)
		{
			EffectComp->SetAsset(Prop.Effect);
		}
		PlaceChild(EffectComp, Prop.EffectOffset);
		EffectComp->SetRelativeScale3D(Prop.EffectScale);
		EffectComp->Activate(true);
	}

	if (Prop.LightIntensity > 0.f)
	{
		UPointLightComponent* LightComp = TakeLightComponent();
		PlaceChild(LightComp, Prop.LightOffset);
		LightComp->SetIntensity(Prop.LightIntensity);
		LightComp->SetAttenuationRadius(Prop.LightRadius);
		LightComp->SetLightColor(Prop.LightColor);
	}
}
