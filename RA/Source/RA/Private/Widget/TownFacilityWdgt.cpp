#include "Widget/TownFacilityWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/DataAsset.h"
#include "Engine/GameInstance.h"
#include "Level/TownFacilityAct.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"

void UTownFacilityWdgt::SetFacility(ATownFacilityAct* InFacility)
{
	Facility = InFacility;
	if (TitleText && InFacility)
	{
		TitleText->SetText(InFacility->GetFacilityName());
	}
	OnFacilitySet();
	RefreshFacility();
}

UPrimaryDataAsset* UTownFacilityWdgt::GetFacilityData() const
{
	return Facility.IsValid() ? Facility->GetFacilityData() : nullptr;
}

void UTownFacilityWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void UTownFacilityWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (CloseButton)
	{
		CloseButton->OnClicked.AddUniqueDynamic(this, &UTownFacilityWdgt::HandleCloseClicked);
	}
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownFacilityWdgt::HandleTownStateChanged);
	}
}

void UTownFacilityWdgt::NativeDestruct()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownFacilityWdgt::HandleTownStateChanged);
	}
	Super::NativeDestruct();
}

UExpeditionSubsys* UTownFacilityWdgt::GetExpeditionSubsys() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

UTownSubsys* UTownFacilityWdgt::GetTownSubsys() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
}

void UTownFacilityWdgt::HandleTownStateChanged()
{
	RefreshFacility();
}

void UTownFacilityWdgt::HandleCloseClicked()
{
	RequestClose();
}
