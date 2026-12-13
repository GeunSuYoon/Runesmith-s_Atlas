#include "Level/TownNPCAct.h"

#include "Animation/AnimSequenceBase.h"
#include "Component/RetargetMeshComp.h"
#include "Components/SkeletalMeshComponent.h"

ATownNPCAct::ATownNPCAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);
	BodyMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	AppearanceMesh = CreateDefaultSubobject<URetargetMeshComp>(TEXT("AppearanceMesh"));
	AppearanceMesh->SetupAttachment(BodyMesh);
	AppearanceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATownNPCAct::BeginPlay()
{
	Super::BeginPlay();
	if (IdleAnimation)
	{
		BodyMesh->PlayAnimation(IdleAnimation, true);
	}
}
