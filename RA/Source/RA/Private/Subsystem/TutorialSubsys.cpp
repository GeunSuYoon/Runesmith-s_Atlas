#include "Subsystem/TutorialSubsys.h"

// 본문: T037 (Codex)

bool UTutorialSubsys::StartTutorial(UTutorialDefinitionDA* Definition, APawn* Pawn)
{
	return false;
}

void UTutorialSubsys::NotifyTutorialEvent(FGameplayTag EventTag)
{
}

void UTutorialSubsys::SkipTutorial()
{
}

int32 UTutorialSubsys::GetNumSteps() const
{
	return ActiveDefinition ? ActiveDefinition->Steps.Num() : 0;
}

bool UTutorialSubsys::GetCurrentStep(FTutorialStep& OutStep) const
{
	return false;
}

bool UTutorialSubsys::IsTutorialCompleted(const UObject* WorldContext)
{
	return false;
}

void UTutorialSubsys::Deinitialize()
{
	Super::Deinitialize();
}

void UTutorialSubsys::StartStep(int32 NewIndex)
{
}

void UTutorialSubsys::FinishTutorial(bool bSkipped)
{
}

void UTutorialSubsys::HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
}

void UTutorialSubsys::UnbindPawnEvents()
{
}
