#include "Data/RuneDefinitionDA.h"

FPrimaryAssetId URuneDefinitionDA::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("Rune"), GetFName());
}

const FRuneStackLevel* URuneDefinitionDA::GetStackLevel(int32 Stack) const
{
	return StackLevels.IsValidIndex(Stack - 1) ? &StackLevels[Stack - 1] : nullptr;
}
