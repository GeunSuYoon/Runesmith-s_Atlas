#include "Data/ArmorDefinitionDA.h"

#include "Engine/AssetManager.h"
#include "RA.h"

FPrimaryAssetId UArmorDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Armor"), GetFName());
}

const FArmorGradeEffect* UArmorDefinitionDA::FindGradeEffect(EEquipmentGrade Grade) const
{
	const FArmorGradeEffect* BestMatch = nullptr;
	for (const FArmorGradeEffect& Effect : GradeEffects)
	{
		if (Effect.Grade == Grade)
		{
			return &Effect;
		}
		if (Effect.Grade < Grade && (!BestMatch || Effect.Grade > BestMatch->Grade))
		{
			BestMatch = &Effect;
		}
	}
	return BestMatch;
}

UArmorDefinitionDA* UArmorDefinitionDA::Resolve(const FPrimaryAssetId& ArmorId)
{
	if (!ArmorId.IsValid())
	{
		return nullptr;
	}

	const FSoftObjectPath Path = UAssetManager::Get().GetPrimaryAssetPath(ArmorId);
	UArmorDefinitionDA* Definition = Path.IsValid() ? Cast<UArmorDefinitionDA>(Path.TryLoad()) : nullptr;
	if (!Definition)
	{
		UE_LOG(LogRA, Warning, TEXT("[Equipment] Missing armor definition: %s"), *ArmorId.ToString());
	}
	return Definition;
}
