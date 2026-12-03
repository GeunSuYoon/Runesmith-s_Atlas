#include "Subsystem/GameOptionSubsys.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UGameOptionSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadConfig();
}

void UGameOptionSubsys::SetCameraShakeEnabled(bool bEnabled)
{
	if (bCameraShakeEnabled == bEnabled)
	{
		return;
	}
	bCameraShakeEnabled = bEnabled;
	SaveConfig();
	OnGameOptionsChanged.Broadcast();
}

void UGameOptionSubsys::SetCameraShakeScale(float NewScale)
{
	NewScale = FMath::Max(0.f, NewScale);
	if (FMath::IsNearlyEqual(CameraShakeScale, NewScale))
	{
		return;
	}
	CameraShakeScale = NewScale;
	SaveConfig();
	OnGameOptionsChanged.Broadcast();
}

void UGameOptionSubsys::SetMouseSensitivityScale(float NewScale)
{
	NewScale = FMath::Clamp(NewScale, MouseSensitivityMin, MouseSensitivityMax);
	if (FMath::IsNearlyEqual(MouseSensitivityScale, NewScale))
	{
		return;
	}
	MouseSensitivityScale = NewScale;
	SaveConfig();
	OnGameOptionsChanged.Broadcast();
}

UGameOptionSubsys* UGameOptionSubsys::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGameOptionSubsys>() : nullptr;
}
