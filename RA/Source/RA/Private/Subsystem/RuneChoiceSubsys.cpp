#include "Subsystem/RuneChoiceSubsys.h"

#include "Data/RuneChoicePoolDA.h"
#include "Data/RuneDefinitionDA.h"
#include "GameFramework/Pawn.h"

// T011: 헤더 계약대로 구현한다.

void URuneChoiceSubsys::Deinitialize()
{
	Super::Deinitialize();
}

bool URuneChoiceSubsys::RequestRuneChoice(APawn* Chooser, const URuneChoicePoolDA* Pool, UObject* Source)
{
	return false;
}

bool URuneChoiceSubsys::RequestCombatRewardChoice(APawn* Chooser, UObject* Source)
{
	return false;
}

bool URuneChoiceSubsys::ConfirmRuneChoice(int32 ChoiceIndex)
{
	return false;
}

bool URuneChoiceSubsys::SkipRuneChoice()
{
	return false;
}

void URuneChoiceSubsys::EnsureChoiceStream()
{
}
