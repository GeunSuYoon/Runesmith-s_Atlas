#include "Subsystem/ExpeditionSubsys.h"

#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY(LogExpedition);

// 본문은 T004(Codex)에서 채운다. 동작 계약은 헤더 주석과 Docs/Tasks/T004-expedition-loop-code.md를 따른다.

void UExpeditionSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

FMapValuation UExpeditionSubsys::EvaluateMap(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record, int32 QuestReward)
{
	return FMapValuation();
}

FMapValuation UExpeditionSubsys::EvaluatePendingMap() const
{
	return FMapValuation();
}

FMapValuation UExpeditionSubsys::EvaluateStoredMap(FGuid MapId) const
{
	return FMapValuation();
}

bool UExpeditionSubsys::StartNewExpedition(UDungeonDefinitionDA* Dungeon)
{
	return false;
}

bool UExpeditionSubsys::StartExpeditionWithStoredMap(FGuid MapId)
{
	return false;
}

bool UExpeditionSubsys::FinishExpedition(APawn* ReturningPawn, bool bSurvived)
{
	return false;
}

int32 UExpeditionSubsys::SellPendingMap()
{
	return 0;
}

bool UExpeditionSubsys::StorePendingMap()
{
	return false;
}

int32 UExpeditionSubsys::SellStoredMap(FGuid MapId)
{
	return 0;
}

bool UExpeditionSubsys::FindStoredMap(FGuid MapId, FStoredMap& OutMap) const
{
	return false;
}

bool UExpeditionSubsys::CanStoreMap() const
{
	return false;
}

bool UExpeditionSubsys::CanDepart() const
{
	return false;
}

void UExpeditionSubsys::SetTownState(const FTownState& NewState)
{
}

int32 UExpeditionSubsys::GetQuestReward(const UDungeonDefinitionDA* Dungeon, const FDungeonMapRecord& Record) const
{
	return 0;
}

bool UExpeditionSubsys::OpenLevel(const TSoftObjectPtr<UWorld>& Level) const
{
	return false;
}
