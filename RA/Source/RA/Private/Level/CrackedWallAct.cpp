#include "Level/CrackedWallAct.h"
#include "Subsystem/ObjectPoolSubsys.h"

#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "GameplayEffect.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/FeedbackSubsys.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName WallColorParamName(TEXT("Color"));
	constexpr float WallCubeMeshSize = 100.f;
}

ACrackedWallAct::ACrackedWallAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	// WorldDynamic: 무기 판정(UComboAttackGA::HitObjectTypes)에 걸리고 플레이어를 막는다.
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

	AmbientEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AmbientEffect"));
	AmbientEffect->SetupAttachment(Root);

	AbilitySystemComp = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComp"));
	StatAttrSet = CreateDefaultSubobject<UStatAttrSet>(TEXT("StatAttrSet"));

	BreakEffectTags.AddTag(RATags::Effect_CrackedWall_Break);
}

UAbilitySystemComponent* ACrackedWallAct::GetAbilitySystemComponent() const
{
	return AbilitySystemComp;
}

void ACrackedWallAct::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 바닥 높이에 세운다. 메시는 100cm 큐브 기준.
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, WallSize.Z * 0.5f));
	Mesh->SetRelativeScale3D(WallSize / WallCubeMeshSize);
}

void ACrackedWallAct::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComp->InitAbilityActorInfo(this, this);
	AbilitySystemComp->OnGameplayEffectAppliedDelegateToSelf.AddUObject(this, &ACrackedWallAct::OnEffectApplied);

	if (UMaterialInterface* Material = Mesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* Mid = Mesh->CreateDynamicMaterialInstance(0, Material))
		{
			Mid->SetVectorParameterValue(WallColorParamName, WallColor);
		}
	}
}

void ACrackedWallAct::InitializeEdge(FIntPoint InCoord, EDungeonDir InDir)
{
	Coord = InCoord;
	Dir = InDir;
	bEdgeInitialized = true;
}

void ACrackedWallAct::OnEffectApplied(UAbilitySystemComponent* SourceASC, const FGameplayEffectSpec& Spec, FActiveGameplayEffectHandle Handle)
{
	FGameplayTagContainer AssetTags;
	Spec.GetAllAssetTags(AssetTags);
	if (AssetTags.HasAny(BreakEffectTags))
	{
		BreakWall();
	}
}

void ACrackedWallAct::BreakWall()
{
	if (bBroken)
	{
		return;
	}
	bBroken = true;

	if (bEdgeInitialized)
	{
		if (UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr)
		{
			DungeonSubsys->SetEdge(Coord, Dir, EDungeonEdge::Passage);
		}
	}

	UE_LOG(LogDungeon, Log, TEXT("금 간 벽 파괴: 칸 (%d,%d) 방향 %d"), Coord.X, Coord.Y, (int32)Dir);
	UFeedbackSubsys::Play(this, BreakFeedback, GetActorLocation(), GetActorRotation());
	OnBroken();
	UObjectPoolSubsys::ReleaseOrDestroy(this);
}

void ACrackedWallAct::OnPoolAcquired_Implementation()
{
	bBroken = false;
	bEdgeInitialized = false;
	if (AbilitySystemComp)
	{
		AbilitySystemComp->RemoveActiveEffects(FGameplayEffectQuery());
	}
}
