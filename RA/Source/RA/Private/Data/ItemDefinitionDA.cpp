#include "Data/ItemDefinitionDA.h"

// 본문: T019

FPrimaryAssetId UItemDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Item"), GetFName());
}

UItemDefinitionDA* UItemDefinitionDA::Resolve(const FPrimaryAssetId& ItemId)
{
	return nullptr;
}
