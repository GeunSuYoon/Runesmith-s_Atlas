#include "Data/RuneChoicePoolDA.h"

#include "Data/RuneDefinitionDA.h"

void URuneChoicePoolDA::DrawChoices(const TMap<FName, int32>& CurrentStacks, FRandomStream& Stream, TArray<URuneDefinitionDA*>& OutChoices,
	const TArray<URuneDefinitionDA*>& ExcludeRunes) const
{
	OutChoices.Reset();

	struct FWeightedRune
	{
		URuneDefinitionDA* Rune;
		double Weight;
	};

	// 에셋에 처음 나온 순서가 난수 구간의 순서를 정한다.
	TArray<FWeightedRune> Candidates;
	TMap<FName, int32> CandidateIndices;
	for (const FRuneChoiceEntry& Entry : Entries)
	{
		URuneDefinitionDA* Rune = Entry.Rune.Get();
		if (!IsValid(Rune) || !FMath::IsFinite(Entry.Weight) || Entry.Weight <= 0.f)
		{
			continue;
		}

		const FName RuneId = Rune->GetRuneId();
		if (bExcludeMaxStacked && CurrentStacks.FindRef(RuneId) >= Rune->MaxStack)
		{
			continue;
		}
		if (ExcludeRunes.ContainsByPredicate([&RuneId](const URuneDefinitionDA* Excluded) { return Excluded && Excluded->GetRuneId() == RuneId; }))
		{
			continue;
		}

		if (const int32* Index = CandidateIndices.Find(RuneId))
		{
			Candidates[*Index].Weight += Entry.Weight;
		}
		else
		{
			CandidateIndices.Add(RuneId, Candidates.Add({Rune, Entry.Weight}));
		}
	}

	const int32 NumChoices = FMath::Clamp(ChoiceCount, 0, Candidates.Num());
	OutChoices.Reserve(NumChoices);
	for (int32 Draw = 0; Draw < NumChoices; ++Draw)
	{
		double TotalWeight = 0.0;
		for (const FWeightedRune& Candidate : Candidates)
		{
			TotalWeight += Candidate.Weight;
		}

		double Roll = Stream.GetFraction() * TotalWeight;
		int32 SelectedIndex = 0;
		for (; SelectedIndex < Candidates.Num() - 1; ++SelectedIndex)
		{
			Roll -= Candidates[SelectedIndex].Weight;
			if (Roll < 0.0)
			{
				break;
			}
		}

		OutChoices.Add(Candidates[SelectedIndex].Rune);
		Candidates.RemoveAt(SelectedIndex, EAllowShrinking::No);
	}
}
