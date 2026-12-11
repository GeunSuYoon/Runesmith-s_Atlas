#include "Widget/ExpeditionReportWdgt.h"

#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/ArmorDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/QuestDefinitionDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Widget/TownItemEntryWdgt.h"

namespace
{
	void SetReportVisibility(UWidget* Widget, bool bVisible)
	{
		if (Widget)
		{
			Widget->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
	}

	FText FormatEquipmentLoss(const FText& Format, const FText& Name, EEquipmentGrade Grade)
	{
		FEquipmentGradeRow GradeRow;
		UEquipmentDS::FindGrade(Grade, GradeRow);
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Name);
		Args.Add(TEXT("Grade"), GradeRow.DisplayName);
		return FText::Format(Format, Args);
	}
}

void UExpeditionReportWdgt::ShowReport(const FExpeditionReport& Report)
{
	SetReportVisibility(SurvivedPanel, Report.bSurvived);
	SetReportVisibility(RescuedPanel, !Report.bSurvived);
	FillItemList(RecoveredList, Report.RecoveredItems);
	SetReportVisibility(RecoveredEmptyNotice, Report.RecoveredItems.IsEmpty());
	FillItemList(KeptList, Report.KeptItems);
	SetReportVisibility(KeptSection, !Report.KeptItems.IsEmpty());
	FillItemList(LostList, Report.LostItems);
	SetReportVisibility(LostSection, !Report.LostItems.IsEmpty());

	if (RecipeUnlockText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), FText::AsNumber(Report.UnlockedRecipeCount));
		RecipeUnlockText->SetText(FText::Format(RecipeUnlockFormat, Args));
		SetReportVisibility(RecipeUnlockText, Report.UnlockedRecipeCount > 0);
	}

	SetReportVisibility(RuneSection, !Report.RuneUnlocks.IsEmpty());
	if (RuneProgressText)
	{
		TArray<FText> Lines;
		for (const FRuneUnlockChange& Change : Report.RuneUnlocks)
		{
			const URuneDefinitionDA* Rune = Cast<URuneDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(Change.RuneId).TryLoad());
			FFormatNamedArguments Args;
			Args.Add(TEXT("Rune"), Rune ? Rune->DisplayName : FText::FromName(Change.RuneId.PrimaryAssetName));
			if (!Change.bUnlocked)
			{
				Args.Add(TEXT("Before"), FText::AsNumber(FMath::FloorToInt(Change.Before * 100.f)));
				Args.Add(TEXT("After"), FText::AsNumber(FMath::FloorToInt(Change.After * 100.f)));
			}
			Lines.Add(FText::Format(Change.bUnlocked ? RuneUnlockedLineFormat : RuneProgressLineFormat, Args));
		}
		RuneProgressText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
	}

	SetReportVisibility(MapLostNotice, Report.bMapLost);
	const bool bLostWeapon = Report.LostWeapon.IsValid();
	const bool bLostArmor = Report.LostArmor.IsValid();
	SetReportVisibility(EquipmentLossSection, bLostWeapon || bLostArmor);
	SetReportVisibility(NoEquipmentLostNotice, !Report.bSurvived && !bLostWeapon && !bLostArmor);
	if (EquipmentLossText)
	{
		TArray<FText> Lines;
		if (bLostWeapon)
		{
			const FWeaponInstance& Weapon = Report.LostWeapon;
			const UWeaponDefinitionDA* Definition = Cast<UWeaponDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(Weapon.Weapon).TryLoad());
			const FText Name = Definition ? Definition->DisplayName : FText::FromName(Weapon.Weapon.PrimaryAssetName);
			Lines.Add(FormatEquipmentLoss(EquipmentLostLineFormat, Name, Weapon.Grade));

			int32 RuneCount = 0;
			for (const FPrimaryAssetId& Rune : Weapon.PermanentRunes)
			{
				if (Rune.IsValid())
				{
					++RuneCount;
				}
			}
			if (RuneCount > 0)
			{
				FFormatNamedArguments Args;
				Args.Add(TEXT("Count"), FText::AsNumber(RuneCount));
				Lines.Add(FText::Format(RunesLostLineFormat, Args));
			}
		}
		if (bLostArmor)
		{
			const FArmorInstance& Armor = Report.LostArmor;
			const UArmorDefinitionDA* Definition = UArmorDefinitionDA::Resolve(Armor.Armor);
			const FText Name = Definition ? Definition->DisplayName : FText::FromName(Armor.Armor.PrimaryAssetName);
			Lines.Add(FormatEquipmentLoss(EquipmentLostLineFormat, Name, Armor.Grade));
		}
		EquipmentLossText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
	}

	SetReportVisibility(RescueWeaponNotice, Report.bRescueWeaponGranted);

	const bool bHasCompletedQuests = !Report.CompletedQuests.IsEmpty();
	SetReportVisibility(QuestSection, bHasCompletedQuests);
	if (QuestText)
	{
		TArray<FText> Lines;
		for (const FPrimaryAssetId& QuestId : Report.CompletedQuests)
		{
			const UQuestDefinitionDA* Quest = UQuestDefinitionDA::Resolve(QuestId);
			FFormatNamedArguments Args;
			Args.Add(TEXT("Quest"), Quest ? Quest->GetDisplayNameSafe() : FText::FromName(QuestId.PrimaryAssetName));
			Lines.Add(FText::Format(QuestCompletedLineFormat, Args));
		}
		if (Report.QuestRewardGold > 0)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Gold"), FText::AsNumber(Report.QuestRewardGold));
			Lines.Add(FText::Format(QuestGoldLineFormat, Args));
		}
		for (const FPrimaryAssetId& RuneId : Report.QuestRewardRunes)
		{
			const URuneDefinitionDA* Rune = Cast<URuneDefinitionDA>(UAssetManager::Get().GetPrimaryAssetPath(RuneId).TryLoad());
			FFormatNamedArguments Args;
			Args.Add(TEXT("Rune"), Rune && !Rune->DisplayName.IsEmpty()
				? Rune->DisplayName : FText::FromName(RuneId.PrimaryAssetName));
			Lines.Add(FText::Format(QuestRuneLineFormat, Args));
		}
		QuestText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
		SetReportVisibility(QuestText, bHasCompletedQuests);
	}
	FillItemList(QuestRewardList, Report.QuestRewardItems);
	SetReportVisibility(QuestRewardList, bHasCompletedQuests && !Report.QuestRewardItems.IsEmpty());

	OnReportShown(Report.bSurvived);
}

void UExpeditionReportWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void UExpeditionReportWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton)
	{
		CloseButton->OnClicked.AddUniqueDynamic(this, &UExpeditionReportWdgt::HandleCloseClicked);
	}
}

void UExpeditionReportWdgt::HandleCloseClicked()
{
	RequestClose();
}

void UExpeditionReportWdgt::FillItemList(UPanelWidget* List, const TArray<FItemStack>& Items)
{
	if (!List)
	{
		return;
	}

	TArray<UTownItemEntryWdgt*> Entries;
	for (UWidget* Child : List->GetAllChildren())
	{
		if (UTownItemEntryWdgt* Entry = Cast<UTownItemEntryWdgt>(Child))
		{
			Entries.Add(Entry);
		}
	}

	int32 Index = 0;
	for (; ItemEntryClass && Index < Items.Num(); ++Index)
	{
		UTownItemEntryWdgt* Entry = Entries.IsValidIndex(Index)
			? Entries[Index] : CreateWidget<UTownItemEntryWdgt>(this, ItemEntryClass);
		if (!Entry || (!Entries.IsValidIndex(Index) && !List->AddChild(Entry)))
		{
			break;
		}

		const FItemStack& Stack = Items[Index];
		Entry->SetEntry(Index, Stack, UItemDefinitionDA::Resolve(Stack.ItemId), 0);
		Entry->SetAction(FText::GetEmpty(), false);
		SetReportVisibility(Entry, true);
	}
	for (; Index < Entries.Num(); ++Index)
	{
		SetReportVisibility(Entries[Index], false);
	}
}
