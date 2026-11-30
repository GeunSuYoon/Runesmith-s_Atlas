#include "Widget/TownHUDWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownHUDWdgt::Refresh()
{
	const UExpeditionSubsys* Expedition = GetExpeditionSubsys();
	GoldValue->SetText(FText::AsNumber(Expedition ? Expedition->GetGold() : 0));

	if (!Expedition || !Expedition->HasPendingResult())
	{
		PendingSection->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FExpeditionResult& Result = Expedition->GetPendingResult();
	const FMapValuation Value = Expedition->EvaluatePendingMap();
	FFormatNamedArguments Args;
	Args.Add(TEXT("Dungeon"), UDungeonDefinitionDA::GetDisplayNameSafe(Result.Dungeon));
	Args.Add(TEXT("MapSeed"), FText::AsNumber(Result.Record.MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
	Args.Add(TEXT("Cells"), FText::AsNumber(Value.VisitedCells));
	Args.Add(TEXT("CellGold"), FText::AsNumber(Value.CellGold));
	Args.Add(TEXT("Marks"), FText::AsNumber(Value.SurveyedMarks));
	Args.Add(TEXT("MarkGold"), FText::AsNumber(Value.MarkGold));
	Args.Add(TEXT("OpenedWalls"), FText::AsNumber(Value.OpenedWalls));
	Args.Add(TEXT("WallGold"), FText::AsNumber(Value.WallGold));
	Args.Add(TEXT("Quest"), FText::AsNumber(Value.QuestReward));
	Args.Add(TEXT("Total"), FText::AsNumber(Value.Total));
	PendingText->SetText(FText::Format(PendingFormat, Args));

	const bool bCanStore = Expedition->CanStoreMap();
	StorePendingButton->SetIsEnabled(bCanStore);
	if (StorageFullNotice)
	{
		StorageFullNotice->SetVisibility(bCanStore ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	PendingSection->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UTownHUDWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	SellPendingButton->OnClicked.AddUniqueDynamic(this, &UTownHUDWdgt::HandleSellPendingClicked);
	StorePendingButton->OnClicked.AddUniqueDynamic(this, &UTownHUDWdgt::HandleStorePendingClicked);
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.AddUniqueDynamic(this, &UTownHUDWdgt::HandleTownStateChanged);
	}
	Refresh();
}

void UTownHUDWdgt::NativeDestruct()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownHUDWdgt::HandleTownStateChanged);
	}
	if (SellPendingButton)
	{
		SellPendingButton->OnClicked.RemoveDynamic(this, &UTownHUDWdgt::HandleSellPendingClicked);
	}
	if (StorePendingButton)
	{
		StorePendingButton->OnClicked.RemoveDynamic(this, &UTownHUDWdgt::HandleStorePendingClicked);
	}
	Super::NativeDestruct();
}

UExpeditionSubsys* UTownHUDWdgt::GetExpeditionSubsys() const
{
	const UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

void UTownHUDWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownHUDWdgt::HandleSellPendingClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->SellPendingMap();
	}
}

void UTownHUDWdgt::HandleStorePendingClicked()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StorePendingMap();
	}
}
