#include "Item/LootDropAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

ALootDropAct::ALootDropAct()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	RootComponent = PickupSphere;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(PickupSphere);

	// T015: 충돌 설정, 엔진 구체 메시·색 (헤더 계약)
}

void ALootDropAct::InitializeDrop(FPrimaryAssetId InItemId, int32 InCount)
{
	ItemId = InItemId;
	Count = InCount;
	OnDropInitialized();
}

void ALootDropAct::BeginPlay()
{
	Super::BeginPlay();

	// T015: PopHeight 연출 (선택)
}
