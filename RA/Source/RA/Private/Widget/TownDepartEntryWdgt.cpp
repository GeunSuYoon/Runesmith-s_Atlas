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
	FFormatNamedArguments Args;
	Args.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(Dungeon));
	LabelText->SetText(FText::Format(LabelFormat, Args));
}

void UTownDepartEntryWdgt::SetCanDepart(bool bCanDepart)
{
	DepartButton->SetIsEnabled(bCanDepart);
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
