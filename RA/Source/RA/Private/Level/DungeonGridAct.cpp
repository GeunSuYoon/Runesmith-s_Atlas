#include "Level/DungeonGridAct.h"

#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"

ADungeonGridAct::ADungeonGridAct()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(GetRootComponent());
	}
#endif
}

void ADungeonGridAct::BeginPlay()
{
	Super::BeginPlay();

	if (bBuildOnBeginPlay)
	{
		BuildDungeon();
	}
}

bool ADungeonGridAct::BuildDungeon()
{
	UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys)
	{
		return false;
	}

	if (!DungeonSubsys->BuildDungeon(Dungeon, MapSeedOverride, RunSeed, GetActorTransform()))
	{
		return false;
	}

	if (bMovePlayerToEntrance)
	{
		DungeonSubsys->MovePlayerToEntrance();
	}
	return true;
}
