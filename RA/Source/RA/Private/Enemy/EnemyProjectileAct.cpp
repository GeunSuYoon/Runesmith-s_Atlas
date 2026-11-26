#include "Enemy/EnemyProjectileAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GAS/Ability/EnemyProjectileGA.h"

AEnemyProjectileAct::AEnemyProjectileAct()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);

	Collision->InitSphereRadius(CollisionRadius);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetGenerateOverlapEvents(true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEnemyProjectileAct::BeginPlay()
{
	Super::BeginPlay();

	if (IsActorBeingDestroyed())
	{
		return;
	}

	Collision->SetSphereRadius(CollisionRadius, false);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AEnemyProjectileAct::OnCollisionOverlap);

	// 발사 순간 이미 겹쳐 있던 대상은 BeginOverlap이 다시 오지 않으므로 한 번 처리한다.
	TArray<AActor*> InitialOverlaps;
	Collision->GetOverlappingActors(InitialOverlaps);
	for (AActor* Other : InitialOverlaps)
	{
		if (IsActorBeingDestroyed())
		{
			return;
		}
		OnCollisionOverlap(Collision, Other, nullptr, INDEX_NONE, false, FHitResult());
	}
	if (IsActorBeingDestroyed())
	{
		return;
	}

	if (Speed > 0.f && MaxDistance > 0.f)
	{
		constexpr float LifeSpanGraceSeconds = 1.f;
		SetLifeSpan(MaxDistance / Speed + LifeSpanGraceSeconds);
	}
	else
	{
		Destroy();
	}
}

void AEnemyProjectileAct::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float StepDistance = FMath::Min(Speed * DeltaSeconds, MaxDistance - TraveledDistance);
	if (StepDistance <= 0.f)
	{
		return;
	}

	const FVector Start = GetActorLocation();
	FHitResult Hit;
	SetActorLocation(Start + GetActorForwardVector() * StepDistance, true, &Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}

	if (Hit.bBlockingHit)
	{
		OnProjectileBlocked(Hit);
		Destroy();
		return;
	}

	TraveledDistance += StepDistance;
	if (TraveledDistance >= MaxDistance)
	{
		Destroy();
	}
}

void AEnemyProjectileAct::InitializeProjectile(UEnemyProjectileGA* InSourceAbility)
{
	SourceAbility = InSourceAbility;
	Collision->IgnoreActorWhenMoving(GetInstigator(), true);
}

void AEnemyProjectileAct::OverrideFlight(float InSpeed, float InMaxDistance)
{
	if (InSpeed > 0.f)
	{
		Speed = InSpeed;
	}
	if (InMaxDistance > 0.f)
	{
		MaxDistance = InMaxDistance;
	}
}

void AEnemyProjectileAct::OnCollisionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	UEnemyProjectileGA* Ability = SourceAbility.Get();
	if (IsActorBeingDestroyed() || !Ability || !IsValid(OtherActor) || OtherActor == GetInstigator()
		|| Collision->GetMoveIgnoreActors().Contains(OtherActor))
	{
		return;
	}

	// Ignore this actor during callbacks and subsequent sweeps if the hit is accepted.
	Collision->IgnoreActorWhenMoving(OtherActor, true);
	if (!Ability->HandleProjectileHit(OtherActor))
	{
		Collision->IgnoreActorWhenMoving(OtherActor, false);
		return;
	}

	if (!IsActorBeingDestroyed())
	{
		OnProjectileHit(OtherActor);
		if (bDestroyOnHit)
		{
			Destroy();
		}
	}
}
