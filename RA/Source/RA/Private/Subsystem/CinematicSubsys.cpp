#include "Subsystem/CinematicSubsys.h"
#include "Subsystem/ObjectPoolSubsys.h"
#include "Framework/RAProfiling.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Character/CombatChar.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "Enemy/EnemyChar.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RAGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/FeedbackSubsys.h"

DEFINE_LOG_CATEGORY_STATIC(LogCinematic, Log, All);

namespace
{
	ACharacter* GetLocalPlayerCharacter(const UWorld* World)
	{
		return Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
	}
}

UCinematicSubsys* UCinematicSubsys::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCinematicSubsys>() : nullptr;
}

bool UCinematicSubsys::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCinematicSubsys::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCinematicSubsys, STATGROUP_Tickables);
}

void UCinematicSubsys::Deinitialize()
{
	StopCinematic();
	Super::Deinitialize();
}

bool UCinematicSubsys::PlayEnemyCinematic(AEnemyChar* InEnemy, const FEnemyHealthCinematic& Cinematic)
{
	RA_PROFILE_SCOPE(RA_PlayEnemyCinematic);
	RA_PROFILE_MARK(TEXT("RA Cinematic Start"));
	if (IsCinematicPlaying() || !IsValid(InEnemy) || InEnemy->IsDead())
	{
		return false;
	}

	Current = Cinematic;
	Enemy = InEnemy;
	PhaseTime = 0.f;
	bRoarFeedbackPlayed = false;
	bSequencePlaying = false;
	bHadSequence = false;

	BeginFreeze();

	LeapStart = InEnemy->GetActorLocation();
	LeapEnd = LeapStart;
	if (Current.bLeapToCellCenter)
	{
		if (const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>())
		{
			FIntPoint Cell;
			if (Dungeon->WorldToCell(LeapStart, Cell))
			{
				const FVector Center = Dungeon->CellToWorld(Cell);
				LeapEnd = FVector(Center.X, Center.Y, LeapStart.Z);
			}
		}
	}

	if (UCharacterMovementComponent* Movement = InEnemy->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Flying);
	}

	Phase = EPhase::Leap;
	UE_LOG(LogCinematic, Log, TEXT("Cinematic start: %s, leap %s -> %s"), *InEnemy->GetName(), *LeapStart.ToCompactString(), *LeapEnd.ToCompactString());
	return true;
}

void UCinematicSubsys::BeginFreeze()
{
	FrozenChars.Reset();
	for (TActorIterator<ACombatChar> It(GetWorld()); It; ++It)
	{
		ACombatChar* Char = *It;
		UAbilitySystemComponent* ASC = Char ? Char->GetAbilitySystemComponent() : nullptr;
		if (!ASC || Char->IsDead() || UObjectPoolSubsys::IsPooledActor(Char))
		{
			continue;
		}
		ASC->AddLooseGameplayTag(RATags::State_Cinematic);
		ASC->AddLooseGameplayTag(RATags::State_Invincible);
		FrozenChars.Add(Char);
	}

	if (ACharacter* Player = GetLocalPlayerCharacter(GetWorld()))
	{
		if (UAbilitySystemComponent* ASC = Cast<ACombatChar>(Player) ? Cast<ACombatChar>(Player)->GetAbilitySystemComponent() : nullptr)
		{
			FGameplayTagContainer CancelTags;
			CancelTags.AddTag(RATags::Ability_Combo);
			CancelTags.AddTag(RATags::Ability_Dodge);
			ASC->CancelAbilities(&CancelTags);
		}
		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}
	}

	OnCinematicStateChanged.Broadcast(true);
}

void UCinematicSubsys::EndFreeze()
{
	for (const TWeakObjectPtr<ACombatChar>& Weak : FrozenChars)
	{
		if (ACombatChar* Char = Weak.Get())
		{
			if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
			{
				ASC->RemoveLooseGameplayTag(RATags::State_Cinematic);
				ASC->RemoveLooseGameplayTag(RATags::State_Invincible);
			}
		}
	}
	FrozenChars.Reset();
}

void UCinematicSubsys::Tick(float DeltaTime)
{
	if (Phase == EPhase::None)
	{
		return;
	}

	AEnemyChar* EnemyChar = Enemy.Get();
	if (!EnemyChar)
	{
		StopCinematic();
		return;
	}

	PhaseTime += DeltaTime;

	if (Phase == EPhase::Leap)
	{
		const float Alpha = FMath::Clamp(PhaseTime / Current.LeapDuration, 0.f, 1.f);
		FVector Location = FMath::Lerp(LeapStart, LeapEnd, Alpha);
		Location.Z += FMath::Sin(Alpha * PI) * Current.LeapHeight;
		EnemyChar->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);

		if (Alpha >= 1.f)
		{
			if (UCharacterMovementComponent* Movement = EnemyChar->GetCharacterMovement())
			{
				Movement->SetMovementMode(MOVE_Walking);
			}
			const float Radius = EnemyChar->GetCapsuleComponent() ? EnemyChar->GetCapsuleComponent()->GetScaledCapsuleRadius() : 100.f;
			PushPlayerAway(LeapEnd, Radius);
			UFeedbackSubsys::Play(this, Current.LandFeedback, LeapEnd, EnemyChar->GetActorRotation());
			StartRoar();
		}
		return;
	}

	// Roar
	if (!bRoarFeedbackPlayed && PhaseTime >= Current.RoarFeedbackDelay)
	{
		bRoarFeedbackPlayed = true;
		UFeedbackSubsys::Play(this, Current.RoarFeedback, EnemyChar->GetActorLocation(), EnemyChar->GetActorRotation());
	}
	const bool bWaitDone = bHadSequence ? !bSequencePlaying : PhaseTime >= Current.HoldDuration;
	if (bWaitDone && bRoarFeedbackPlayed)
	{
		StopCinematic();
	}
}

void UCinematicSubsys::PushPlayerAway(const FVector& Center, float Radius)
{
	ACharacter* Player = GetLocalPlayerCharacter(GetWorld());
	if (!Player)
	{
		return;
	}
	const float PlayerRadius = Player->GetCapsuleComponent() ? Player->GetCapsuleComponent()->GetScaledCapsuleRadius() : 40.f;
	const float MinDistance = Radius + PlayerRadius + 20.f;
	FVector Offset = Player->GetActorLocation() - Center;
	Offset.Z = 0.f;
	if (Offset.SizeSquared() >= FMath::Square(MinDistance))
	{
		return;
	}
	const FVector Dir = Offset.IsNearlyZero() ? -Player->GetActorForwardVector().GetSafeNormal2D() : Offset.GetSafeNormal();
	const FVector Target = FVector(Center.X, Center.Y, Player->GetActorLocation().Z) + Dir * MinDistance;
	Player->TeleportTo(Target, Player->GetActorRotation());
}

void UCinematicSubsys::StartRoar()
{
	RA_PROFILE_SCOPE(RA_CinematicRoar);
	RA_PROFILE_MARK(TEXT("RA Cinematic Roar"));
	Phase = EPhase::Roar;
	PhaseTime = 0.f;

	AEnemyChar* EnemyChar = Enemy.Get();
	ACharacter* Player = GetLocalPlayerCharacter(GetWorld());

	// 적이 플레이어를 바라본다
	FRotator Facing = EnemyChar->GetActorRotation();
	if (Player)
	{
		const FVector ToPlayer = (Player->GetActorLocation() - EnemyChar->GetActorLocation()).GetSafeNormal2D();
		if (!ToPlayer.IsNearlyZero())
		{
			Facing = ToPlayer.Rotation();
			EnemyChar->SetActorRotation(Facing);
		}
	}

	if (Current.RoarAnimation)
	{
		if (UAnimInstance* Anim = EnemyChar->GetMesh() ? EnemyChar->GetMesh()->GetAnimInstance() : nullptr)
		{
			if (UAnimMontage* Montage = Cast<UAnimMontage>(Current.RoarAnimation))
			{
				Anim->Montage_Play(Montage, Current.RoarAnimPlayRate);
			}
			else
			{
				Anim->PlaySlotAnimationAsDynamicMontage(Current.RoarAnimation, Current.RoarAnimSlot, 0.1f, 0.1f, Current.RoarAnimPlayRate);
			}
		}
	}

	ULevelSequence* Sequence = nullptr;
	{
		RA_PROFILE_SCOPE(RA_CinematicLoadSequence);
		Sequence = Current.Sequence.LoadSynchronous();
	}
	if (!Sequence)
	{
		return;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bDisableMovementInput = true;
	Settings.bDisableLookAtInput = true;
	Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;

	ALevelSequenceActor* OutActor = nullptr;
	ULevelSequencePlayer* SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), Sequence, Settings, OutActor);
	if (!SequencePlayer || !OutActor)
	{
		UE_LOG(LogCinematic, Warning, TEXT("Cinematic: failed to create sequence player for %s"), *Sequence->GetName());
		return;
	}

	SequenceActor = OutActor;
	OutActor->bOverrideInstanceData = true;
	if (UDefaultLevelSequenceInstanceData* InstanceData = Cast<UDefaultLevelSequenceInstanceData>(OutActor->DefaultInstanceData))
	{
		InstanceData->TransformOrigin = FTransform(FRotator(0.f, Facing.Yaw, 0.f), LeapEnd);
	}
	if (!Current.ActorBindingTag.IsNone())
	{
		OutActor->SetBindingByTag(Current.ActorBindingTag, { EnemyChar });
	}
	if (!Current.PlayerBindingTag.IsNone() && Player)
	{
		OutActor->SetBindingByTag(Current.PlayerBindingTag, { Player });
	}

	SequencePlayer->OnFinished.AddDynamic(this, &UCinematicSubsys::HandleSequenceFinished);
	bSequencePlaying = true;
	bHadSequence = true;
	SequencePlayer->Play();
}

void UCinematicSubsys::HandleSequenceFinished()
{
	bSequencePlaying = false;
	if (!bRoarFeedbackPlayed)
	{
		// 시퀀스가 포효 피드백 시간보다 짧으면 Tick이 피드백 뒤에 끝낸다
		return;
	}
	StopCinematic();
}

void UCinematicSubsys::StopCinematic()
{
	RA_PROFILE_MARK(TEXT("RA Cinematic End"));
	if (Phase == EPhase::None)
	{
		return;
	}
	Phase = EPhase::None;

	if (AEnemyChar* EnemyChar = Enemy.Get())
	{
		if (UCharacterMovementComponent* Movement = EnemyChar->GetCharacterMovement())
		{
			if (Movement->MovementMode == MOVE_Flying)
			{
				Movement->SetMovementMode(MOVE_Walking);
			}
		}
	}

	if (ALevelSequenceActor* Actor = SequenceActor.Get())
	{
		if (ULevelSequencePlayer* SequencePlayer = Actor->GetSequencePlayer())
		{
			SequencePlayer->OnFinished.RemoveAll(this);
			if (SequencePlayer->IsPlaying())
			{
				SequencePlayer->Stop();
			}
		}
		Actor->Destroy();
	}
	SequenceActor = nullptr;
	bSequencePlaying = false;

	EndFreeze();
	Enemy.Reset();
	UE_LOG(LogCinematic, Log, TEXT("Cinematic end"));
	OnCinematicStateChanged.Broadcast(false);
}
