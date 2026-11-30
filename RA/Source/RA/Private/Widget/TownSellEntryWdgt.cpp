#include "Widget/TownSellEntryWdgt.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownSellEntryWdgt::SetEntry(int32 InIndex, const FText& Name, UTexture2D* InIcon, const FText& GradeName, const FLinearColor& GradeColor, int32 Price, bool bCanSell)
{
	EntryIndex = InIndex;
}

void UTownSellEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownSellEntryWdgt::HandleSellClicked()
{
}
