#include "Level/TrainingZoneVol.h"

#include "Components/BoxComponent.h"
#include "Components/BrushComponent.h"
#include "Engine/World.h"
#include "Framework/RAPC.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/TutorialSubsys.h"
#include "TimerManager.h"

namespace
{
	constexpr float TutorialStartPollInterval = 0.1f;
}

ATrainingZoneVol::ATrainingZoneVol()
{
	GetBrushComponent()->SetCollisionProfileName(TEXT("Trigger"));
	GetBrushComponent()->SetGenerateOverlapEvents(true);
	SetActorHiddenInGame(true);

	ZoneBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneBox"));
	ZoneBox->SetupAttachment(GetRootComponent());
	ZoneBox->SetBoxExtent(FVector(800.f, 600.f, 300.f));
	ZoneBox->SetCollisionProfileName(TEXT("Trigger"));
	ZoneBox->SetGenerateOverlapEvents(true);
}

void ATrainingZoneVol::BeginPlay()
{
	Super::BeginPlay();

	if (TutorialDefinition && !UTutorialSubsys::IsTutorialCompleted(this))
	{
		StartTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ATrainingZoneVol::TryStartTutorial);
	}
}

void ATrainingZoneVol::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(StartTimer);
	if (APawn* Pawn = InsidePawn.Get())
	{
		NotifyActorEndOverlap(Pawn);
	}
	Super::EndPlay(EndPlayReason);
}

void ATrainingZoneVol::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	APawn* Pawn = Cast<APawn>(OtherActor);
	ARAPC* PC = Pawn && Pawn->IsPlayerControlled() ? Cast<ARAPC>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController() || InsidePawn == Pawn)
	{
		return;
	}

	InsidePawn = Pawn;
	bSavedCombatInput = PC->IsCombatInputEnabled();
	bSavedMapInput = PC->IsMapInputEnabled();
	if (bEnableCombatInput)
	{
		PC->SetCombatInputEnabled(true);
	}
	if (bEnableMapInput)
	{
		PC->SetMapInputEnabled(true);
	}
}

void ATrainingZoneVol::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APawn* Pawn = InsidePawn.Get();
	if (!Pawn || Pawn != OtherActor)
	{
		return;
	}

	InsidePawn.Reset();
	if (ARAPC* PC = Cast<ARAPC>(Pawn->GetController()))
	{
		PC->SetCombatInputEnabled(bSavedCombatInput);
		PC->SetMapInputEnabled(bSavedMapInput);
	}
}

void ATrainingZoneVol::TryStartTutorial()
{
	UWorld* World = GetWorld();
	UTutorialSubsys* Tutorial = World->GetSubsystem<UTutorialSubsys>();
	if (!Tutorial || !TutorialDefinition || TutorialDefinition->Steps.IsEmpty()
		|| Tutorial->IsTutorialActive() || UTutorialSubsys::IsTutorialCompleted(this))
	{
		return;
	}

	ARAPC* PC = World->GetFirstPlayerController<ARAPC>();
	APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	if (!IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		const float Delay = FMath::Min(TutorialStartPollInterval, TutorialStartTimeout - StartWaited);
		if (Delay > 0.f)
		{
			StartWaited += Delay;
			GetWorldTimerManager().SetTimer(StartTimer, this, &ATrainingZoneVol::TryStartTutorial, Delay, false);
		}
		return;
	}

	FVector Location = GetComponentsBoundingBox().GetCenter();
	Location.Z = Pawn->GetActorLocation().Z;
	FRotator Rotation = Pawn->GetActorRotation();
	if (IsValid(TutorialStartPoint))
	{
		Location = TutorialStartPoint->GetActorLocation();
		Rotation = TutorialStartPoint->GetActorRotation();
	}
	if (Pawn->TeleportTo(Location, Rotation))
	{
		if (InsidePawn.Get() != Pawn && IsOverlappingActor(Pawn))
		{
			NotifyActorBeginOverlap(Pawn);
		}
		Tutorial->StartTutorial(TutorialDefinition, Pawn);
	}
}
