#include "Data/RuneChoicePoolDA.h"

#include "Data/RuneDefinitionDA.h"

void URuneChoicePoolDA::DrawChoices(const TMap<FName, int32>& CurrentStacks, FRandomStream& Stream, TArray<URuneDefinitionDA*>& OutChoices) const
{
	// T011: 헤더 계약대로 구현한다.
	OutChoices.Reset();
}
