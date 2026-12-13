#include "Level/RuneShrineAct.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/RuneChoicePoolDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GAS/RAGameplayTags.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/RuneChoiceSubsys.h"
#include "UObject/ConstructorHelpers.h"

ARuneShrineAct::ARuneShrineAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -25.f));
	// 표식(원기둥)과 헷갈리지 않게 기본 모습은 원뿔이다.
	Mesh->SetRelativeScale3D(FVector(0.9f, 0.9f, 1.3f));
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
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
	InteractSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractSphere->SetGenerateOverlapEvents(true);
}

bool ARuneShrineAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (bUsed || !IsValid(InstigatorPawn) || !GetWorld())
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorPawn);
	const URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
	return (!ASC || !ASC->HasMatchingGameplayTag(RATags::State_Dead)) && RuneChoice && !RuneChoice->HasPendingChoice();
}

void ARuneShrineAct::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	const URuneChoicePoolDA* Pool = OverridePool;
	if (!Pool)
	{
		const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>();
		const UDungeonDefinitionDA* Definition = Dungeon ? Dungeon->GetDefinition() : nullptr;
		Pool = Definition ? Definition->RuneChoicePool.Get() : nullptr;
	}

	URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>();
	// 요청 이벤트를 받은 구독자가 그 자리에서 선택을 끝낼 수도 있다.
	RuneChoice->OnRuneChoiceResolved.AddUniqueDynamic(this, &ARuneShrineAct::HandleRuneChoiceResolved);
	if (!RuneChoice->RequestRuneChoice(InstigatorPawn, Pool, this))
	{
		RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &ARuneShrineAct::HandleRuneChoiceResolved);
	}
}

void ARuneShrineAct::BeginPlay()
{
	Super::BeginPlay();
	ApplyColor(ReadyColor);
}

void ARuneShrineAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>())
	{
		RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &ARuneShrineAct::HandleRuneChoiceResolved);
	}
	Super::EndPlay(EndPlayReason);
}

void ARuneShrineAct::HandleRuneChoiceResolved(UObject* Source, URuneDefinitionDA* Chosen)
{
	if (Source != this)
	{
		return;
	}

	if (URuneChoiceSubsys* RuneChoice = GetWorld()->GetSubsystem<URuneChoiceSubsys>())
	{
		RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &ARuneShrineAct::HandleRuneChoiceResolved);
	}
	if (Chosen)
	{
		bUsed = true;
		ApplyColor(UsedColor);
		OnShrineUsed(Chosen);
		if (UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>())
		{
			Dungeon->NotifyPlacementUsed(this);
		}
	}
}

void ARuneShrineAct::ApplyColor(const FLinearColor& Color)
{
	// 모든 머티리얼 칸에 넣는다(메시가 여러 칸이면 "Color" 파라미터가 있는 칸만 바뀐다, 2026-12-13 성소 수정 메시).
	static const FName ColorParameter(TEXT("Color"));
	for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Index));
		if (!Material)
		{
			Material = Mesh->CreateDynamicMaterialInstance(Index);
		}
		if (Material)
		{
			Material->SetVectorParameterValue(ColorParameter, Color);
		}
	}
}

FText ARuneShrineAct::GetInteractLabel_Implementation(APawn* InstigatorPawn) const
{
	return InteractLabel;
}

void ARuneShrineAct::OnPoolAcquired_Implementation()
{
	bUsed = false;
	ApplyColor(ReadyColor);
}

void ARuneShrineAct::OnPoolReleased_Implementation()
{
	if (URuneChoiceSubsys* RuneChoice = GetWorld() ? GetWorld()->GetSubsystem<URuneChoiceSubsys>() : nullptr)
	{
		RuneChoice->OnRuneChoiceResolved.RemoveDynamic(this, &ARuneShrineAct::HandleRuneChoiceResolved);
	}
}

void ARuneShrineAct::RestoreUsed()
{
	bUsed = true;
	ApplyColor(UsedColor);
}
