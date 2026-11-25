#include "Widget/TownScreenWdgt.h"

#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedRef<STextBlock> MakeTownText(const FText& Text, int32 FontSize, const FLinearColor& Color)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", FontSize))
			.ColorAndOpacity(Color);
	}

	TSharedRef<SButton> MakeTownButton(const FText& Text, int32 FontSize, const FLinearColor& Color, FOnClicked OnClicked, bool bEnabled = true)
	{
		return SNew(SButton)
			.OnClicked(MoveTemp(OnClicked))
			.IsEnabled(bEnabled)
			[
				MakeTownText(Text, FontSize, Color)
			];
	}

	FText GetDungeonName(const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon)
	{
		const UDungeonDefinitionDA* Definition = Dungeon.LoadSynchronous();
		if (Definition && !Definition->DisplayName.IsEmpty())
		{
			return Definition->DisplayName;
		}
		return FText::FromString(Dungeon.GetAssetName());
	}

	FFormatNamedArguments MakeMapArguments(const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon, int32 MapSeed, const FMapValuation& Value)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Dungeon"), GetDungeonName(Dungeon));
		Args.Add(TEXT("MapSeed"), FText::AsNumber(MapSeed, &FNumberFormattingOptions::DefaultNoGrouping()));
		Args.Add(TEXT("Cells"), FText::AsNumber(Value.VisitedCells));
		Args.Add(TEXT("Marks"), FText::AsNumber(Value.SurveyedMarks));
		Args.Add(TEXT("Total"), FText::AsNumber(Value.Total));
		return Args;
	}
}

void UTownScreenWdgt::Refresh()
{
	if (!ContentBox)
	{
		return;
	}

	ContentBox->ClearChildren();
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		AddHeaderSection(*Expedition);
		AddPendingSection(*Expedition);
		AddStoredMapsSection(*Expedition);
		AddDepartSection(*Expedition);
	}
	else
	{
		ContentBox->AddSlot().AutoHeight()
		[
			MakeTownText(TitleText, TitleFontSize, TextColor)
		];
	}
}

void UTownScreenWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.AddDynamic(this, &UTownScreenWdgt::HandleTownStateChanged);
	}
}

void UTownScreenWdgt::NativeDestruct()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &UTownScreenWdgt::HandleTownStateChanged);
	}

	Super::NativeDestruct();
}

TSharedRef<SWidget> UTownScreenWdgt::RebuildWidget()
{
	const TSharedRef<SBorder> Panel = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(PanelColor)
		.Padding(PanelPadding)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ContentBox, SVerticalBox)
			]
		];

	Refresh();
	return Panel;
}

void UTownScreenWdgt::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ContentBox.Reset();
}

UExpeditionSubsys* UTownScreenWdgt::GetExpeditionSubsys() const
{
	UGameInstance* GameInstance = IsDesignTime() ? nullptr : GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}

void UTownScreenWdgt::AddHeaderSection(UExpeditionSubsys& Expedition)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Gold"), FText::AsNumber(Expedition.GetGold()));

	ContentBox->AddSlot().AutoHeight()
	[
		MakeTownText(TitleText, TitleFontSize, TextColor)
	];
	ContentBox->AddSlot().AutoHeight()
	[
		MakeTownText(FText::Format(GoldFormat, Args), FontSize, TextColor)
	];
}

void UTownScreenWdgt::AddPendingSection(UExpeditionSubsys& Expedition)
{
	if (!Expedition.HasPendingResult())
	{
		return;
	}

	const FExpeditionResult& Result = Expedition.GetPendingResult();
	const FMapValuation Value = Expedition.EvaluatePendingMap();
	FFormatNamedArguments Args = MakeMapArguments(Result.Dungeon, Result.Record.MapSeed, Value);
	Args.Add(TEXT("CellGold"), FText::AsNumber(Value.CellGold));
	Args.Add(TEXT("MarkGold"), FText::AsNumber(Value.MarkGold));
	Args.Add(TEXT("Quest"), FText::AsNumber(Value.QuestReward));
	const bool bCanStore = Expedition.CanStoreMap();

	ContentBox->AddSlot().AutoHeight().Padding(0.f, SectionSpacing, 0.f, 0.f)
	[
		MakeTownText(PendingHeaderText, FontSize, TextColor)
	];
	ContentBox->AddSlot().AutoHeight()
	[
		MakeTownText(FText::Format(PendingFormat, Args), FontSize, TextColor)
	];
	ContentBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeTownButton(SellText, FontSize, TextColor, FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleSellPending))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeTownButton(StoreText, FontSize, TextColor, FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleStorePending), bCanStore)
		]
	];

	if (!bCanStore)
	{
		ContentBox->AddSlot().AutoHeight()
		[
			MakeTownText(StorageFullText, FontSize, TextColor)
		];
	}
}

void UTownScreenWdgt::AddStoredMapsSection(UExpeditionSubsys& Expedition)
{
	ContentBox->AddSlot().AutoHeight().Padding(0.f, SectionSpacing, 0.f, 0.f)
	[
		MakeTownText(StoredHeaderText, FontSize, TextColor)
	];

	const TArray<FStoredMap>& StoredMaps = Expedition.GetStoredMaps();
	if (StoredMaps.IsEmpty())
	{
		ContentBox->AddSlot().AutoHeight()
		[
			MakeTownText(EmptyStorageText, FontSize, TextColor)
		];
		return;
	}

	const bool bCanDepart = Expedition.CanDepart();
	for (const FStoredMap& Map : StoredMaps)
	{
		const FMapValuation Value = Expedition.EvaluateStoredMap(Map.MapId);
		const FFormatNamedArguments Args = MakeMapArguments(Map.Dungeon, Map.Record.MapSeed, Value);

		ContentBox->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MakeTownText(FText::Format(StoredMapFormat, Args), FontSize, TextColor)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTownButton(DepartStoredText, FontSize, TextColor,
					FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleDepartStoredMap, Map.MapId), bCanDepart)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTownButton(SellText, FontSize, TextColor, FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleSellStoredMap, Map.MapId))
			]
		];
	}
}

void UTownScreenWdgt::AddDepartSection(UExpeditionSubsys& Expedition)
{
	ContentBox->AddSlot().AutoHeight().Padding(0.f, SectionSpacing, 0.f, 0.f)
	[
		MakeTownText(DepartHeaderText, FontSize, TextColor)
	];

	const bool bCanDepart = Expedition.CanDepart();
	for (const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon : GetDefault<UExpeditionDS>()->ExpeditionDungeons)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Dungeon"), GetDungeonName(Dungeon));
		ContentBox->AddSlot().AutoHeight().HAlign(HAlign_Left)
		[
			MakeTownButton(FText::Format(DepartNewFormat, Args), FontSize, TextColor,
				FOnClicked::CreateUObject(this, &UTownScreenWdgt::HandleDepartNew, Dungeon), bCanDepart)
		];
	}
}

FReply UTownScreenWdgt::HandleSellPending()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->SellPendingMap();
	}
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleStorePending()
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StorePendingMap();
	}
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleSellStoredMap(FGuid MapId)
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->SellStoredMap(MapId);
	}
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleDepartStoredMap(FGuid MapId)
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StartExpeditionWithStoredMap(MapId);
	}
	return FReply::Handled();
}

FReply UTownScreenWdgt::HandleDepartNew(TSoftObjectPtr<UDungeonDefinitionDA> Dungeon)
{
	if (UExpeditionSubsys* Expedition = GetExpeditionSubsys())
	{
		Expedition->StartNewExpedition(Dungeon.LoadSynchronous());
	}
	return FReply::Handled();
}

void UTownScreenWdgt::HandleTownStateChanged()
{
	Refresh();
}
