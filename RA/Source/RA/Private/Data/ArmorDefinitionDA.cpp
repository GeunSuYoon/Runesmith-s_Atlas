#include "Data/ArmorDefinitionDA.h"

#include "Engine/AssetManager.h"
#include "RA.h"

FPrimaryAssetId UArmorDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Armor"), GetFName());
}

const FArmorGradeEffect* UArmorDefinitionDA::FindGradeEffect(EEquipmentGrade Grade) const
{
	// TODO(T023): 계약대로 구현
	return nullptr;
}

UArmorDefinitionDA* UArmorDefinitionDA::Resolve(const FPrimaryAssetId& ArmorId)
{
	// TODO(T023): UItemDefinitionDA::Resolve와 같은 방식
	return nullptr;
}
