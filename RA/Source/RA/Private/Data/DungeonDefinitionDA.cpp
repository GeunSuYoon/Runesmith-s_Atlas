#include "Data/DungeonDefinitionDA.h"

FPrimaryAssetId UDungeonDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Dungeon"), GetFName());
}

UDataTable* UDungeonDefinitionDA::GetGridPresetTable(int32 FloorIndex) const
{
	const FDungeonFloorDef* Floor = GetFloor(FloorIndex);
	return (Floor && Floor->GridPresetTable) ? Floor->GridPresetTable.Get() : GridPresetTable.Get();
}
