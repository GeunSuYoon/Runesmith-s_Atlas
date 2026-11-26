#include "GAS/Ability/ItemReturnGA.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"

bool UItemReturnGA::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const APawn* Pawn = Cast<APawn>(ActorInfo->AvatarActor.Get());
	const UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	return Dungeon && Dungeon->GetDefinition() && Dungeon->HasDungeon();
}

void UItemReturnGA::UseItem()
{
	APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	if (UExpeditionSubsys* Expedition = UGameInstance::GetSubsystem<UExpeditionSubsys>(Pawn ? Pawn->GetGameInstance() : nullptr))
	{
		Expedition->FinishExpedition(Pawn, true);
	}
}
