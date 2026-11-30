#include "Data/ShopDefinitionDA.h"

FPrimaryAssetId UShopDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("Shop")), GetFName());
}

int32 UShopDefinitionDA::GetNextUnlockSpent(int32 Spent) const
{
	int32 Next = -1;
	for (const FShopEntry& Entry : Entries)
	{
		if (Entry.RequiredSpent > Spent && (Next < 0 || Entry.RequiredSpent < Next))
		{
			Next = Entry.RequiredSpent;
		}
	}
	return Next;
}
