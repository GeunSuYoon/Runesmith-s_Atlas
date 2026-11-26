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

	// T016: 충돌 설정, 기본 메시 (헤더 계약)
}

void AEnemyProjectileAct::BeginPlay()
{
	Super::BeginPlay();

	// T016: 겹침 바인딩, LifeSpan
}

void AEnemyProjectileAct::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// T016: sweep 이동, 거리 확인
}

void AEnemyProjectileAct::InitializeProjectile(UEnemyProjectileGA* InSourceAbility)
{
	SourceAbility = InSourceAbility;
}

void AEnemyProjectileAct::OnCollisionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// T016: 헤더 계약 "겹침/막힘 처리"
}
