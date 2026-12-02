#include "Subsystem/QuestSubsys.h"

#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionData.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/EnemyEncounterSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"

DEFINE_LOG_CATEGORY(LogQuest);

namespace
{
	void AddMergedStack(TArray<FItemStack>& Stacks, const FItemStack& Stack)
	{
		if (Stack.IsEmpty())
		{
			return;
		}
		for (FItemStack& Existing : Stacks)
		{
			if (Existing.ItemId == Stack.ItemId)
			{
				Existing.Count += Stack.Count;
				return;
			}
		}
		Stacks.Add(Stack);
	}

	FText GetMarkLabel(const UDungeonDefinitionDA* Dungeon, FName RowName)
	{
		if (Dungeon && Dungeon->MarkTable)
		{
			if (const FDungeonMarkRow* Row = Dungeon->MarkTable->FindRow<FDungeonMarkRow>(RowName, TEXT("Quest"), false))
			{
				if (!Row->DisplayName.IsEmpty())
				{
					return Row->DisplayName;
				}
			}
		}
		return FText::FromName(RowName);
	}
}

void UQuestSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UExpeditionSubsys>();
	Collection.InitializeDependency<UTownSubsys>();
	Super::Initialize(Collection);
}

bool UQuestSubsys::IsQuestCompleted(FPrimaryAssetId QuestId) const
{
	const UExpeditionSubsys* Expedition = GetGameInstance()->GetSubsystem<UExpeditionSubsys>();
	return Expedition && QuestId.IsValid() && Expedition->GetTownState().CompletedQuests.Contains(QuestId);
}

bool UQuestSubsys::ArePrerequisitesMet(const UQuestDefinitionDA* Quest) const
{
	if (!Quest)
	{
		return false;
	}
	for (const FPrimaryAssetId& Prerequisite : Quest->PrerequisiteQuests)
	{
		if (!IsQuestCompleted(Prerequisite))
		{
			return false;
		}
	}
	return true;
}

bool UQuestSubsys::IsQuestActive(const UQuestDefinitionDA* Quest) const
{
	return Quest && ArePrerequisitesMet(Quest) && !IsQuestCompleted(Quest->GetPrimaryAssetId());
}

TArray<UQuestDefinitionDA*> UQuestSubsys::GetVisibleQuests() const
{
	TArray<UQuestDefinitionDA*> Quests;
	for (const FPrimaryAssetId& QuestId : UQuestDefinitionDA::GetAllQuestIds())
	{
		UQuestDefinitionDA* Quest = UQuestDefinitionDA::Resolve(QuestId);
		if (Quest && ArePrerequisitesMet(Quest))
		{
			Quests.Add(Quest);
		}
	}
	return Quests;
}

TArray<UQuestDefinitionDA*> UQuestSubsys::GetActiveQuestsForDungeon(const UDungeonDefinitionDA* Dungeon) const
{
	TArray<UQuestDefinitionDA*> Quests;
	if (!Dungeon)
	{
		return Quests;
	}
	for (UQuestDefinitionDA* Quest : GetVisibleQuests())
	{
		if (IsQuestActive(Quest) && Quest->Dungeon.ToSoftObjectPath() == FSoftObjectPath(Dungeon))
		{
			Quests.Add(Quest);
		}
	}
	return Quests;
}

TArray<FQuestConditionState> UQuestSubsys::GetConditionStates(const UQuestDefinitionDA* Quest, const UWorld* World) const
{
	TArray<FQuestConditionState> States;
	if (!Quest)
	{
		return States;
	}

	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	const UEnemyEncounterSubsys* Encounter = World ? World->GetSubsystem<UEnemyEncounterSubsys>() : nullptr;
	const UDungeonDefinitionDA* DungeonDefinition = Quest->Dungeon.LoadSynchronous();

	// 같은 던전에 있을 때만 이번 출정 기록을 센다.
	const bool bInQuestDungeon = Dungeon && Dungeon->HasDungeon() && Dungeon->GetDefinition() == DungeonDefinition;
	TArray<FName> SurveyedRows;
	if (bInQuestDungeon)
	{
		Dungeon->GetSurveyedMarkRowNames(SurveyedRows);
	}

	TArray<FName> MarkRows;
	for (const FName RowName : Quest->RequiredMarks)
	{
		if (!RowName.IsNone() && !MarkRows.Contains(RowName))
		{
			MarkRows.Add(RowName);
		}
	}
	for (const FName RowName : MarkRows)
	{
		FQuestConditionState& State = States.AddDefaulted_GetRef();
		State.Kind = EQuestConditionKind::Mark;
		State.Label = GetMarkLabel(DungeonDefinition, RowName);
		State.Required = Quest->RequiredMarks.FilterByPredicate([RowName](const FName Name) { return Name == RowName; }).Num();
		State.Current = FMath::Min(SurveyedRows.FilterByPredicate([RowName](const FName Name) { return Name == RowName; }).Num(), State.Required);
	}

	TArray<UClass*> KillClasses;
	for (const TSoftClassPtr<AEnemyChar>& KillClass : Quest->RequiredKills)
	{
		UClass* Loaded = KillClass.LoadSynchronous();
		if (Loaded && !KillClasses.Contains(Loaded))
		{
			KillClasses.Add(Loaded);
		}
	}
	for (UClass* KillClass : KillClasses)
	{
		FQuestConditionState& State = States.AddDefaulted_GetRef();
		State.Kind = EQuestConditionKind::Kill;
		State.Label = KillClass->GetDefaultObject<AEnemyChar>()->GetEnemyDisplayName();
		State.Required = Quest->RequiredKills.FilterByPredicate([KillClass](const TSoftClassPtr<AEnemyChar>& Class) { return Class.Get() == KillClass; }).Num();
		State.Current = (bInQuestDungeon && Encounter) ? FMath::Min(Encounter->GetRunKillCount(KillClass), State.Required) : 0;
	}
	return States;
}

bool UQuestSubsys::AreConditionsMet(const UQuestDefinitionDA* Quest, const UWorld* World) const
{
	if (!Quest)
	{
		return false;
	}
	for (const FQuestConditionState& State : GetConditionStates(Quest, World))
	{
		if (!State.IsDone())
		{
			return false;
		}
	}
	return true;
}

int32 UQuestSubsys::CompleteQuestsOnReturn(const UWorld* World, FDungeonMapRecord& InOutRecord, FExpeditionReport& InOutReport)
{
	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	UExpeditionSubsys* Expedition = GetGameInstance()->GetSubsystem<UExpeditionSubsys>();
	UTownSubsys* Town = GetGameInstance()->GetSubsystem<UTownSubsys>();
	if (!Dungeon || !Dungeon->HasDungeon() || !Expedition || !Town)
	{
		return 0;
	}

	int32 CompletedCount = 0;
	for (UQuestDefinitionDA* Quest : GetActiveQuestsForDungeon(Dungeon->GetDefinition()))
	{
		if (!AreConditionsMet(Quest, World))
		{
			continue;
		}

		const FPrimaryAssetId QuestId = Quest->GetPrimaryAssetId();
		Expedition->GetMutableTownState().CompletedQuests.AddUnique(QuestId);
		InOutRecord.CompletedQuests.AddUnique(QuestId);
		InOutReport.CompletedQuests.Add(QuestId);
		InOutReport.QuestRewardGold += FMath::Max(0, Quest->RewardGold);

		InOutReport.UnlockedRecipeCount += Town->AddTownItems(Quest->RewardItems);
		for (const FItemStack& Stack : Quest->RewardItems)
		{
			AddMergedStack(InOutReport.QuestRewardItems, Stack);
		}
		for (const FPrimaryAssetId& RuneId : Quest->RewardRunes)
		{
			if (RuneId.IsValid() && Town->UnlockRune(RuneId))
			{
				InOutReport.QuestRewardRunes.Add(RuneId);
			}
		}

		++CompletedCount;
		UE_LOG(LogQuest, Log, TEXT("의뢰 완료: %s (완료금 %dG, 아이템 %d줄, 룬 %d개)"),
			*QuestId.ToString(), Quest->RewardGold, Quest->RewardItems.Num(), Quest->RewardRunes.Num());
	}
	return CompletedCount;
}

int32 UQuestSubsys::GetQuestRewardGold(const FDungeonMapRecord& Record)
{
	int32 Gold = 0;
	for (const FPrimaryAssetId& QuestId : Record.CompletedQuests)
	{
		if (const UQuestDefinitionDA* Quest = UQuestDefinitionDA::Resolve(QuestId))
		{
			Gold += FMath::Max(0, Quest->RewardGold);
		}
	}
	return Gold;
}

UQuestDefinitionDA* UQuestSubsys::FindCompletionQuest(const TArray<FPrimaryAssetId>& QuestIds)
{
	for (const FPrimaryAssetId& QuestId : QuestIds)
	{
		UQuestDefinitionDA* Quest = UQuestDefinitionDA::Resolve(QuestId);
		if (Quest && !Quest->CompletionTitle.IsEmpty())
		{
			return Quest;
		}
	}
	return nullptr;
}
