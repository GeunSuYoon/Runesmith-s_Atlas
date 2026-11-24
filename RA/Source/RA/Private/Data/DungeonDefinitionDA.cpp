#include "Data/DungeonDefinitionDA.h"

FPrimaryAssetId UDungeonDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Dungeon"), GetFName());
}
