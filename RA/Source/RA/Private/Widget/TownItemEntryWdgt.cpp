#include "Widget/TownItemEntryWdgt.h"

#include "Data/ItemDefinitionDA.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownItemEntryWdgt::SetEntry(int32 InIndex, const FItemStack& Stack, const UItemDefinitionDA* Definition, int32 Price)
{
	EntryIndex = InIndex;
}

void UTownItemEntryWdgt::SetAction(const FText& Label, bool bEnabled)
{
}

void UTownItemEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownItemEntryWdgt::HandleActionClicked()
{
}
