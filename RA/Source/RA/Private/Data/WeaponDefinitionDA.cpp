#include "Data/WeaponDefinitionDA.h"

#include "Animation/AnimSequenceBase.h"

FPrimaryAssetId UWeaponDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Weapon"), GetFName());
}

bool UWeaponDefinitionDA::UsesStepAnimations() const
{
	if (ComboMontage || Steps.Num() == 0)
	{
		return false;
	}
	for (const FWeaponComboStep& Step : Steps)
	{
		if (!Step.Animation)
		{
			return false;
		}
	}
	return true;
}

bool UWeaponDefinitionDA::HasPlayableCombo() const
{
	return Steps.Num() > 0 && (ComboMontage || UsesStepAnimations());
}
