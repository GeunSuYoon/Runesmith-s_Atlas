#include "Widget/TownStoredMapEntryWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

void UTownStoredMapEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	DepartButton->OnClicked.AddUniqueDynamic(this, &UTownStoredMapEntryWdgt::HandleDepartClicked);
	SellButton->OnClicked.AddUniqueDynamic(this, &UTownStoredMapEntryWdgt::HandleSellClicked);
	OnNativeDestruct.AddWeakLambda(this, [this](UUserWidget*)
	{
		DepartButton->OnClicked.RemoveDynamic(this, &UTownStoredMapEntryWdgt::HandleDepartClicked);
		SellButton->OnClicked.RemoveDynamic(this, &UTownStoredMapEntryWdgt::HandleSellClicked);
		OnNativeDestruct.RemoveAll(this);
	});
}

void UTownStoredMapEntryWdgt::SetStoredMap(const FStoredMap& Map, const FMapValuation& Value, bool bCanDepart)
{
	MapId = Map.MapId;
	FFormatNamedArguments Args;
	Args.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(Map.Dungeon));
	Args.Add(TEXT("MapSeed"), FText::AsNumber(Map.Record.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
	Args.Add(TEXT("Cells"), FText::AsNumber(Value.VisitedCells));
	Args.Add(TEXT("Marks"), FText::AsNumber(Value.SurveyedMarks));
	Args.Add(TEXT("OpenedWalls"), FText::AsNumber(Value.OpenedWalls));
	Args.Add(TEXT("WallGold"), FText::AsNumber(Value.WallGold));
	Args.Add(TEXT("Total"), FText::AsNumber(Value.Total));
	InfoText->SetText(FText::Format(InfoFormat, Args));
	DepartButton->SetIsEnabled(bCanDepart);
}

UExpeditionSubsys* UTownStoredMapEntryWdgt::GetExpeditionSubsys() const
{
	UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

void UTownStoredMapEntryWdgt::HandleDepartClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StartExpeditionWithStoredMap(MapId);
	}
}

void UTownStoredMapEntryWdgt::HandleSellClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->SellStoredMap(MapId);
	}
}
