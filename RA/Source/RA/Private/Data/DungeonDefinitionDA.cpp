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
	// TODO(T006): DisplayName → 에셋 이름 → 빈 문구 순서로 돌려준다.
	return FText::GetEmpty();
}
