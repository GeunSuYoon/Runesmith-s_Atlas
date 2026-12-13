#include "Subsystem/FeedbackSubsys.h"
#include "Framework/RAProfiling.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Subsystem/GameOptionSubsys.h"

void UFeedbackSubsys::PlayFeedback(const FImpactFeedback& Feedback, FVector Location, FRotator Rotation)
{
	UWorld* World = GetWorld();
	if (Feedback.IsEmpty() || !World || !World->IsGameWorld())
	{
		return;
	}

	if (Feedback.Effect)
	{
		UNiagaraComponent* EffectComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Feedback.Effect,
			Location + Rotation.RotateVector(Feedback.EffectOffset), Rotation, Feedback.EffectScale, true);
		if (EffectComp && Feedback.Effect->IsLooping())
		{
			// 루프 이펙트는 스스로 끝나지 않으므로 정해진 시간 뒤 끄고(자동 제거가 켜져 있어 그 뒤 사라진다)
			TWeakObjectPtr<UNiagaraComponent> WeakComp = EffectComp;
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, [WeakComp]()
			{
				if (UNiagaraComponent* Comp = WeakComp.Get())
				{
					Comp->Deactivate();
				}
			}, Feedback.LoopingEffectDuration, false);
		}
	}
	if (Feedback.Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Feedback.Sound, Location, Rotation,
			Feedback.VolumeMultiplier, Feedback.PitchMultiplier);
	}
	if (Feedback.CameraShake)
	{
		PlayCameraShake(Feedback.CameraShake, Feedback.ShakeScale, Location, Feedback.ShakeMaxDistance);
	}
}

void UFeedbackSubsys::PlayCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale, FVector Location, float MaxDistance)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !ShakeClass || Scale <= 0.f)
	{
		return;
	}

	const UGameOptionSubsys* Options = UGameOptionSubsys::Get(this);
	if (!Options || !Options->IsCameraShakeEnabled())
	{
		return;
	}
	const float ScaledIntensity = Scale * Options->GetCameraShakeScale();
	if (ScaledIntensity <= 0.f)
	{
		return;
	}

	const APlayerController* Controller = UGameplayStatics::GetPlayerController(World, 0);
	if (!Controller || !Controller->IsLocalController() || !Controller->PlayerCameraManager)
	{
		return;
	}
	if (MaxDistance > 0.f)
	{
		const APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0);
		if (!Pawn || FVector::DistSquared(Pawn->GetActorLocation(), Location) >= FMath::Square(static_cast<double>(MaxDistance)))
		{
			return;
		}
	}

	Controller->PlayerCameraManager->StartCameraShake(ShakeClass, ScaledIntensity);
}

void UFeedbackSubsys::Play(const UObject* WorldContext, const FImpactFeedback& Feedback, const FVector& Location, const FRotator& Rotation)
{
	RA_PROFILE_SCOPE(RA_FeedbackPlay);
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
