#include "Subsystem/FeedbackSubsys.h"

// 본문: T036 (Codex)

void UFeedbackSubsys::PlayFeedback(const FImpactFeedback& Feedback, FVector Location, FRotator Rotation)
{
}

void UFeedbackSubsys::PlayCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale, FVector Location, float MaxDistance)
{
}

void UFeedbackSubsys::Play(const UObject* WorldContext, const FImpactFeedback& Feedback, const FVector& Location, const FRotator& Rotation)
{
	if (Feedback.IsEmpty() || !WorldContext)
	{
		return;
	}
	if (UWorld* World = WorldContext->GetWorld())
	{
		if (UFeedbackSubsys* Subsys = World->GetSubsystem<UFeedbackSubsys>())
		{
			Subsys->PlayFeedback(Feedback, Location, Rotation);
		}
	}
}

bool UFeedbackSubsys::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
