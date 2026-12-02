#include "Level/TrainingZoneVol.h"

// 본문: T037 (Codex)

ATrainingZoneVol::ATrainingZoneVol()
{
}

void ATrainingZoneVol::BeginPlay()
{
	Super::BeginPlay();
}

void ATrainingZoneVol::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ATrainingZoneVol::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
}

void ATrainingZoneVol::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
}

void ATrainingZoneVol::TryStartTutorial()
{
}
