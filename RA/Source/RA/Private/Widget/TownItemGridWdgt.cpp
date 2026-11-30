#include "Widget/TownItemGridWdgt.h"

#include "Data/ShopDefinitionDA.h"
#include "Widget/TownItemEntryWdgt.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownItemGridWdgt::Refresh()
{
}

void UTownItemGridWdgt::SetShop(const UShopDefinitionDA* InShop)
{
	Shop = InShop;
}

void UTownItemGridWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void UTownItemGridWdgt::NativeDestruct()
{
	Super::NativeDestruct();
}

void UTownItemGridWdgt::HandleTownStateChanged()
{
}

void UTownItemGridWdgt::HandleEntryAction(int32 EntryIndex)
{
}
