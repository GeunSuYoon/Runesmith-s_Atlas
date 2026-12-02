#include "Widget/QuestTrackerWdgt.h"

#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/EnemyEncounterSubsys.h"
#include "Subsystem/QuestSubsys.h"

void UQuestTrackerWdgt::Refresh()
{
	const UWorld* World = GetWorld();
	const UDungeonSubsys* Dungeon = UWorld::GetSubsystem<UDungeonSubsys>(World);
	const UQuestSubsys* Quests = UGameInstance::GetSubsystem<UQuestSubsys>(GetGameInstance());
	const TArray<UQuestDefinitionDA*> ActiveQuests = Dungeon && Quests
		? Quests->GetActiveQuestsForDungeon(Dungeon->GetDefinition()) : TArray<UQuestDefinitionDA*>();

	UWidget* Root = TrackerRoot ? TrackerRoot.Get() : this;
	Root->SetVisibility(ActiveQuests.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (!TrackerText)
	{
		return;
	}

	TArray<FText> Lines;
	for (const UQuestDefinitionDA* Quest : ActiveQuests)
	{
		if (!Lines.IsEmpty())
		{
			Lines.Add(FText::GetEmpty());
		}
		FFormatNamedArguments QuestArgs;
		QuestArgs.Add(TEXT("Quest"), Quest->GetDisplayNameSafe());
		Lines.Add(FText::Format(QuestHeaderFormat, QuestArgs));

		bool bReadyToReturn = true;
		for (const FQuestConditionState& Condition : Quests->GetConditionStates(Quest, World))
		{
			const bool bDone = Condition.IsDone();
			bReadyToReturn &= bDone;

			FFormatNamedArguments Args;
			Args.Add(TEXT("Label"), Condition.Label);
			Args.Add(TEXT("Current"), FText::AsNumber(Condition.Current));
			Args.Add(TEXT("Required"), FText::AsNumber(Condition.Required));
			Lines.Add(FText::Format(bDone ? ConditionDoneFormat : ConditionPendingFormat, Args));
		}
		if (bReadyToReturn)
		{
			Lines.Add(ReturnReadyText);
		}
	}
	TrackerText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
}

void UQuestTrackerWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UWorld* World = GetWorld();
	if (UDungeonSubsys* Dungeon = UWorld::GetSubsystem<UDungeonSubsys>(World))
	{
		Dungeon->OnDungeonBuilt.AddUniqueDynamic(this, &UQuestTrackerWdgt::HandleDungeonChanged);
		Dungeon->OnFloorChanged.AddUniqueDynamic(this, &UQuestTrackerWdgt::HandleFloorChanged);
		Dungeon->OnMarkSurveyed.AddUniqueDynamic(this, &UQuestTrackerWdgt::HandleMarkSurveyed);
	}
	if (UEnemyEncounterSubsys* Encounter = UWorld::GetSubsystem<UEnemyEncounterSubsys>(World))
	{
		Encounter->OnEnemyKilled.AddUniqueDynamic(this, &UQuestTrackerWdgt::HandleEnemyKilled);
	}
	Refresh();
}

void UQuestTrackerWdgt::NativeDestruct()
{
	UWorld* World = GetWorld();
	if (UDungeonSubsys* Dungeon = UWorld::GetSubsystem<UDungeonSubsys>(World))
	{
		Dungeon->OnDungeonBuilt.RemoveDynamic(this, &UQuestTrackerWdgt::HandleDungeonChanged);
		Dungeon->OnFloorChanged.RemoveDynamic(this, &UQuestTrackerWdgt::HandleFloorChanged);
		Dungeon->OnMarkSurveyed.RemoveDynamic(this, &UQuestTrackerWdgt::HandleMarkSurveyed);
	}
	if (UEnemyEncounterSubsys* Encounter = UWorld::GetSubsystem<UEnemyEncounterSubsys>(World))
	{
		Encounter->OnEnemyKilled.RemoveDynamic(this, &UQuestTrackerWdgt::HandleEnemyKilled);
	}
	Super::NativeDestruct();
}

void UQuestTrackerWdgt::HandleDungeonChanged()
{
	Refresh();
}

void UQuestTrackerWdgt::HandleFloorChanged(int32 FloorIndex)
{
	Refresh();
}

void UQuestTrackerWdgt::HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName)
{
	Refresh();
}

void UQuestTrackerWdgt::HandleEnemyKilled(AEnemyChar* Enemy)
{
	Refresh();
}
