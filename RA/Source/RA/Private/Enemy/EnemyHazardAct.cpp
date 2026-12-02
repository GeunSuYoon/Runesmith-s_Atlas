#include "Enemy/EnemyHazardAct.h"

#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

// 본문은 T033(Codex)이 채운다. 헤더의 동작 계약을 따른다.

AEnemyHazardAct::AEnemyHazardAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Area = CreateDefaultSubobject<USphereComponent>(TEXT("Area"));
	SetRootComponent(Area);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Area);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// T033: Area 충돌 설정(Pawn만 Overlap)
}

void AEnemyHazardAct::InitializeHazard(UAbilitySystemComponent* InOwnerASC, const TArray<FEnemyAttackEffect>& InEffects, float InLifeSpanOverride)
{
	// T033
}

void AEnemyHazardAct::BeginPlay()
{
	Super::BeginPlay();
	// T033
}

void AEnemyHazardAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// T033: 타이머 정리
	Super::EndPlay(EndPlayReason);
}

void AEnemyHazardAct::Pulse()
{
	// T033
}

bool AEnemyHazardAct::IsValidHazardTarget(AActor* Target) const
{
	// T033
	return false;
}
