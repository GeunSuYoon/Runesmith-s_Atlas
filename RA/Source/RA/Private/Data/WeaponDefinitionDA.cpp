#include "Data/WeaponDefinitionDA.h"

FPrimaryAssetId UWeaponDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Weapon"), GetFName());
}
