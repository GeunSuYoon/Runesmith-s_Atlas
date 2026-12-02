#include "Data/QuestDefinitionDA.h"

#include "Engine/AssetManager.h"

FPrimaryAssetId UQuestDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("Quest")), GetFName());
}

UQuestDefinitionDA* UQuestDefinitionDA::Resolve(const FPrimaryAssetId& QuestId)
{
	if (!QuestId.IsValid())
	{
		return nullptr;
	}

	const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(QuestId);
	return Path.IsValid() ? Cast<UQuestDefinitionDA>(Path.TryLoad()) : nullptr;
}

TArray<FPrimaryAssetId> UQuestDefinitionDA::GetAllQuestIds()
{
	TArray<FPrimaryAssetId> QuestIds;
	UAssetManager::Get().GetPrimaryAssetIdList(FPrimaryAssetType(TEXT("Quest")), QuestIds);

	TMap<FPrimaryAssetId, int32> SortOrders;
	for (const FPrimaryAssetId& QuestId : QuestIds)
	{
		if (const UQuestDefinitionDA* Quest = Resolve(QuestId))
		{
			SortOrders.Add(QuestId, Quest->SortOrder);
		}
	}

	QuestIds.Sort([&SortOrders](const FPrimaryAssetId& A, const FPrimaryAssetId& B)
	{
		const int32 OrderA = SortOrders.FindRef(A);
		const int32 OrderB = SortOrders.FindRef(B);
		return OrderA == OrderB ? A.PrimaryAssetName.LexicalLess(B.PrimaryAssetName) : OrderA < OrderB;
	});
	return QuestIds;
}

FText UQuestDefinitionDA::GetDisplayNameSafe() const
{
	return DisplayName.IsEmpty() ? FText::FromName(GetFName()) : DisplayName;
}
