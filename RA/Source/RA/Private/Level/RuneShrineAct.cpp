#include "Level/RuneShrineAct.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/RuneChoicePoolDA.h"
#include "Data/RuneDefinitionDA.h"

// T011: 헤더 계약대로 구현한다. (생성자 컴포넌트 구성 포함)

ARuneShrineAct::ARuneShrineAct()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool ARuneShrineAct::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return false;
}

void ARuneShrineAct::Interact_Implementation(APawn* InstigatorPawn)
{
}

void ARuneShrineAct::BeginPlay()
{
	Super::BeginPlay();
}

void ARuneShrineAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ARuneShrineAct::HandleRuneChoiceResolved(UObject* Source, URuneDefinitionDA* Chosen)
{
}

void ARuneShrineAct::ApplyColor(const FLinearColor& Color)
{
}
