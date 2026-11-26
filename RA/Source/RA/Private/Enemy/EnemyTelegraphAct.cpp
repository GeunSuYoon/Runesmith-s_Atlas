#include "Enemy/EnemyTelegraphAct.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

AEnemyTelegraphAct::AEnemyTelegraphAct()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	ShapeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShapeMesh"));
	ShapeMesh->SetupAttachment(RootComponent);
	ShapeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShapeMesh->SetCanEverAffectNavigation(false);
	ShapeMesh->SetCastShadow(false);
}

void AEnemyTelegraphAct::SetShape(float Start, float Length, float Width, float Duration)
{
	if (ShapeMesh)
	{
		ShapeMesh->SetRelativeLocation(FVector(Start + Length * 0.5f, 0.f, HeightOffset));
		ShapeMesh->SetRelativeScale3D(FVector(FMath::Max(Length, 1.f) / MeshSize, FMath::Max(Width, 1.f) / MeshSize, 1.f));
	}
	OnTelegraphShown(Length, Width, Duration);
}
