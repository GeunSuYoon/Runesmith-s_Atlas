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

FText UDungeonDefinitionDA::GetDisplayNameSafe(const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon)
{
	if (Dungeon.IsNull())
	{
		return FText::GetEmpty();
	}

	const UDungeonDefinitionDA* Definition = Dungeon.LoadSynchronous();
	if (Definition && !Definition->DisplayName.IsEmpty())
	{
		return Definition->DisplayName;
	}
	return FText::FromString(Dungeon.GetAssetName());
}
