#include "Widget/TownRecipeEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/EquipmentDS.h"
#include "Data/ItemDefinitionDA.h"
#include "Data/RecipeDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownRecipeEntryWdgt::SetEntry(int32 InIndex, const URecipeDefinitionDA* Recipe, ECraftBlockReason Reason, const TArray<int32>& MaterialHave)
{
	EntryIndex = InIndex;
	SetVisibility(Recipe ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (CraftButton)
	{
		CraftButton->SetIsEnabled(Recipe && Reason == ECraftBlockReason::None);
	}
	if (!Recipe)
	{
		return;
	}

	if (NameText)
	{
		NameText->SetText(Recipe->GetDisplayNameSafe());
	}
	if (Icon)
	{
		UTexture2D* Texture = Recipe->GetIconSafe();
		Icon->SetBrushFromTexture(Texture);
		Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (GradeText)
	{
		FEquipmentGradeRow Grade;
		const bool bShowGrade = Recipe->OutputType != ERecipeOutputType::Rune &&
			UEquipmentDS::FindGrade(Recipe->OutputGrade, Grade);
		GradeText->SetText(Grade.DisplayName);
		GradeText->SetColorAndOpacity(Grade.Color);
		GradeText->SetVisibility(bShowGrade ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (GoldText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Gold"), FText::AsNumber(Recipe->GoldCost));
		GoldText->SetText(FText::Format(GoldFormat, Args));
	}
	if (MaterialsText)
	{
		TArray<FText> MaterialLines;
		MaterialLines.Reserve(Recipe->Materials.Num());
		for (int32 Index = 0; Index < Recipe->Materials.Num(); ++Index)
		{
			const FItemStack& Material = Recipe->Materials[Index];
			const UItemDefinitionDA* Definition = UItemDefinitionDA::Resolve(Material.ItemId);
			FFormatNamedArguments Args;
			Args.Add(TEXT("Name"), Definition ? Definition->DisplayName : FText::FromName(Material.ItemId.PrimaryAssetName));
			Args.Add(TEXT("Have"), FText::AsNumber(MaterialHave.IsValidIndex(Index) ? MaterialHave[Index] : 0));
			Args.Add(TEXT("Need"), FText::AsNumber(Material.Count));
			MaterialLines.Add(FText::Format(MaterialFormat, Args));
		}
		MaterialsText->SetText(FText::Join(FText::FromString(TEXT("\n")), MaterialLines));
	}
	if (OwnedText)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		const UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), FText::AsNumber(Town ? Town->GetOwnedCraftOutputCount(Recipe->GetPrimaryAssetId()) : 0));
		OwnedText->SetText(FText::Format(OwnedFormat, Args));
	}
	if (ReasonText)
	{
		const FText* Text = Reason == ECraftBlockReason::None ? nullptr : ReasonTexts.Find(Reason);
		FText Display = Text ? *Text : FText::GetEmpty();
		// 룬이 잠겨 있으면 누적 해금률을 문구에 넣는다(M2-6, 사용자 요청 12-02). 문구 인자: {Percent} = 지금 해금률, {PerReturn} = 귀환 한 번에 룬 하나당 증가량(%)
		const UGameInstance* GameInstance = GetGameInstance();
		const UTownSubsys* Town = GameInstance ? GameInstance->GetSubsystem<UTownSubsys>() : nullptr;
		if (Text && Reason == ECraftBlockReason::RuneLocked && Town)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Percent"), FText::AsNumber(FMath::FloorToInt(Town->GetRuneUnlockProgress(Recipe->OutputId) * 100.f)));
			Args.Add(TEXT("PerReturn"), FText::AsNumber(FMath::RoundToInt(Town->GetRuneProgressPerReturn(Recipe->OutputId) * 100.f)));
			Display = FText::Format(*Text, Args);
		}
		ReasonText->SetText(Display);
		ReasonText->SetVisibility(Text && !Text->IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTownRecipeEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (CraftButton)
	{
		CraftButton->OnClicked.AddUniqueDynamic(this, &UTownRecipeEntryWdgt::HandleCraftClicked);
	}
}

void UTownRecipeEntryWdgt::HandleCraftClicked()
{
	if (EntryIndex != INDEX_NONE && CraftButton && CraftButton->GetIsEnabled())
	{
		OnCraftClicked.Broadcast(EntryIndex);
	}
}
