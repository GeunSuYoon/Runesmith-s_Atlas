#include "Widget/TownEquipEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/ArmorDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Subsystem/ExpeditionSubsys.h"

namespace
{
	void SetEquipmentDisplay(UTextBlock* Name, UImage* Icon, UTextBlock* GradeText, const FText& DisplayName,
		UTexture2D* Texture, EEquipmentGrade Grade, bool bShowGrade)
	{
		if (Name)
		{
			Name->SetText(DisplayName);
		}
		if (Icon)
		{
			Icon->SetBrushFromTexture(Texture);
			Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (GradeText)
		{
			FEquipmentGradeRow GradeRow;
			if (bShowGrade)
			{
				UEquipmentDS::FindGrade(Grade, GradeRow);
			}
			GradeText->SetText(GradeRow.DisplayName);
			GradeText->SetColorAndOpacity(GradeRow.Color);
			GradeText->SetVisibility(bShowGrade ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UTownEquipEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (SelectButton)
	{
		SelectButton->OnClicked.AddUniqueDynamic(this, &UTownEquipEntryWdgt::HandleSelectClicked);
	}
	if (EquipButton)
	{
		EquipButton->OnClicked.AddUniqueDynamic(this, &UTownEquipEntryWdgt::HandleEquipClicked);
	}
}

void UTownEquipEntryWdgt::NativeDestruct()
{
	if (SelectButton)
	{
		SelectButton->OnClicked.RemoveDynamic(this, &UTownEquipEntryWdgt::HandleSelectClicked);
	}
	if (EquipButton)
	{
		EquipButton->OnClicked.RemoveDynamic(this, &UTownEquipEntryWdgt::HandleEquipClicked);
	}
	Super::NativeDestruct();
}

void UTownEquipEntryWdgt::SetWeapon(const FWeaponInstance& InWeapon, bool bEquipped, bool bSelected)
{
	InstanceId = InWeapon.Id;
	bIsWeapon = true;

	const bool bValidWeapon = InWeapon.IsValid() && InstanceId.IsValid();
	const UWeaponDefinitionDA* Definition = InWeapon.IsValid()
		? Cast<UWeaponDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(InWeapon.Weapon).TryLoad())
		: nullptr;
	SetEquipmentDisplay(NameText, Icon, GradeText, Definition ? Definition->DisplayName : FText::GetEmpty(),
		Definition ? Definition->Icon.Get() : nullptr, InWeapon.Grade, InWeapon.IsValid());

	if (SelectButton)
	{
		SelectButton->SetIsEnabled(bValidWeapon);
	}
	if (EquipButton)
	{
		EquipButton->SetIsEnabled(bValidWeapon && !bEquipped);
	}
	if (EquippedMark)
	{
		EquippedMark->SetVisibility(bEquipped ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (SelectedFrame)
	{
		SelectedFrame->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownEquipEntryWdgt::SetArmor(const FArmorInstance& InArmor, bool bEquipped)
{
	InstanceId = InArmor.Id;
	bIsWeapon = false;

	const bool bHasArmor = InArmor.IsValid();
	const UArmorDefinitionDA* Definition = bHasArmor ? UArmorDefinitionDA::Resolve(InArmor.Armor) : nullptr;
	const FText DisplayName = Definition ? Definition->DisplayName : (bHasArmor ? FText::GetEmpty() : UnarmoredText);
	SetEquipmentDisplay(NameText, Icon, GradeText, DisplayName, Definition ? Definition->Icon.Get() : nullptr,
		InArmor.Grade, bHasArmor);

	if (SelectButton)
	{
		SelectButton->SetIsEnabled(false);
	}
	if (EquipButton)
	{
		EquipButton->SetIsEnabled(!bEquipped);
	}
	if (EquippedMark)
	{
		EquippedMark->SetVisibility(bEquipped ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (SelectedFrame)
	{
		SelectedFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTownEquipEntryWdgt::HandleSelectClicked()
{
	if (bIsWeapon && InstanceId.IsValid() && GetIsEnabled() && SelectButton && SelectButton->GetIsEnabled())
	{
		OnEntrySelected.Broadcast(InstanceId);
	}
}

void UTownEquipEntryWdgt::HandleEquipClicked()
{
	if (!GetIsEnabled() || !EquipButton || !EquipButton->GetIsEnabled())
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	if (Expedition)
	{
		if (bIsWeapon)
		{
			Expedition->EquipWeapon(InstanceId);
		}
		else
		{
			Expedition->EquipArmor(InstanceId);
		}
	}
}
