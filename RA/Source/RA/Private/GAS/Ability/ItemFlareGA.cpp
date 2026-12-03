#include "GAS/Ability/ItemFlareGA.h"

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/DungeonSubsys.h"

bool UItemFlareGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const APawn* Pawn = Cast<APawn>(ActorInfo->AvatarActor.Get());
	const UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	FIntPoint PlayerCell;
	return Dungeon && Dungeon->HasDungeon() && Dungeon->GetPlayerCell(PlayerCell);
}

void UItemFlareGA::UseItem()
{
	APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	FIntPoint PlayerCell;
	if (!Dungeon || !Dungeon->GetPlayerCell(PlayerCell))
	{
		return;
	}

	TArray<FIntPoint> Coords;
	for (const FDungeonCell& Cell : Dungeon->GetLayout().Cells)
	{
		const FIntPoint Delta = Cell.Coord - PlayerCell;
		if (FMath::Abs(Delta.X) + FMath::Abs(Delta.Y) <= RevealRadius)
		{
			Coords.Add(Cell.Coord);
		}
	}
	Dungeon->RevealCells(Coords);

	if (LightClass && LightDuration > 0.f)
	{
		FActorSpawnParameters Params;
		Params.Owner = Pawn;
		if (AActor* Light = World->SpawnActor<AActor>(LightClass, Pawn->GetActorTransform(), Params))
		{
			Light->AttachToActor(Pawn, FAttachmentTransformRules::KeepWorldTransform);
			Light->SetLifeSpan(LightDuration);
		}
	}
	else if (LightDuration > 0.f && LightIntensity > 0.f)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(Pawn, NAME_None, RF_Transient);
		Light->SetupAttachment(Pawn->GetRootComponent());
		Light->SetRelativeLocation(LightOffset);
		Light->SetIntensity(LightIntensity);
		Light->SetAttenuationRadius(LightRadius);
		Light->SetLightColor(LightColor);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		TWeakObjectPtr<UPointLightComponent> WeakLight = Light;
		FTimerHandle Timer;
		World->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateLambda([WeakLight]()
		{
			if (UPointLightComponent* L = WeakLight.Get())
			{
				L->DestroyComponent();
			}
		}), LightDuration, false);
	}
}
