#include "Level/DungeonReturnAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Subsystem/ExpeditionSubsys.h"

// 본문은 T004(Codex)에서 채운다. ADungeonStairsAct와 같은 구성(루트·납작한 큐브 판·InteractSphere·Color 파라미터)으로 만든다.

ADungeonReturnAct::ADungeonReturnAct()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool ADungeonReturnAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return false;
}

void ADungeonReturnAct::Interact_Implementation(APawn* InstigatorPawn)
{
}

void ADungeonReturnAct::BeginPlay()
{
	Super::BeginPlay();
}
