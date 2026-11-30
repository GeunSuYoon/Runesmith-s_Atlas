#include "Widget/TownShopEntryWdgt.h"

#include "Data/ItemDefinitionDA.h"

// ---- 아래 본문은 T028 (Codex) ----

void UTownShopEntryWdgt::SetEntry(int32 InIndex, const UItemDefinitionDA* Definition, int32 Price, bool bUnlocked, int32 RequiredSpent, int32 OwnedCount, bool bCanBuy)
{
	EntryIndex = InIndex;
}

void UTownShopEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownShopEntryWdgt::HandleBuyClicked()
{
}
