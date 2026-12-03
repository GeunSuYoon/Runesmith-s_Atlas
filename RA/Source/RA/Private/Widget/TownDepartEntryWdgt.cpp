#include "Widget/TownDepartEntryWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

void UTownDepartEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	DepartButton->OnClicked.AddUniqueDynamic(this, &UTownDepartEntryWdgt::HandleDepartClicked);
	OnNativeDestruct.AddWeakLambda(this, [this](UUserWidget*)
	{
		DepartButton->OnClicked.RemoveDynamic(this, &UTownDepartEntryWdgt::HandleDepartClicked);
		OnNativeDestruct.RemoveAll(this);
	});
}

void UTownDepartEntryWdgt::SetDungeon(const TSoftObjectPtr<UDungeonDefinitionDA>& InDungeon)
{
	Dungeon = InDungeon;
	RefreshLabel(GetPrice());
}

void UTownDepartEntryWdgt::SetCanDepart(bool bCanDepart)
{
	const int32 Price = GetPrice();
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	const bool bAffordable = !Expedition || Expedition->GetGold() >= Price;
	DepartButton->SetIsEnabled(bCanDepart && bAffordable);
	RefreshLabel(Price);
}

int32 UTownDepartEntryWdgt::GetPrice() const
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	return Expedition ? Expedition->GetNewMapPrice(Dungeon.LoadSynchronous()) : 0;
}

void UTownDepartEntryWdgt::RefreshLabel(int32 Price)
{
	FFormatNamedArguments PriceArgs;
	PriceArgs.Add(TEXT("Price"), FText::AsNumber(Price));
	FFormatNamedArguments Args;
	Args.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(Dungeon));
	Args.Add(TEXT("Cost"), Price > 0 ? FText::Format(PriceFormat, PriceArgs) : FreeText);
	LabelText->SetText(FText::Format(LabelFormat, Args));
}

void UTownDepartEntryWdgt::HandleDepartClicked()
{
	if (UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->StartNewExpedition(Dungeon.LoadSynchronous());
		}
	}
}
