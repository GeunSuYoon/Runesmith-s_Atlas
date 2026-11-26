#include "Enemy/EnemyChar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AI/EnemyAIC.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Data/EnemyDropRow.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "Item/LootDropAct.h"
#include "Subsystem/EnemyEncounterSubsys.h"

AEnemyChar::AEnemyChar()
{
	AIControllerClass = AEnemyAIC::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	ActionBlockedTags.AddTag(RATags::State_Staggered);
	ActionBlockedTags.AddTag(RATags::Status_Stun);
	ActionBlockedTags.AddTag(RATags::Status_Knockback);
	ActionBlockedTags.AddTag(RATags::State_Dead);
}

bool AEnemyChar::CanAct() const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	return !IsDead() && ASC && !ASC->HasAnyMatchingGameplayTags(ActionBlockedTags);
}

void AEnemyChar::BeginPlay()
{
	if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>())
	{
		Encounter->RegisterEnemy(this);
		bRegisteredToEncounter = true;
	}

	Super::BeginPlay();

	if (IsActorBeingDestroyed() || IsDead())
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	for (const FGameplayTag& Tag : ActionBlockedTags)
	{
		ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &AEnemyChar::OnActionBlockedTagChanged);
	}
	if (!CanAct())
	{
		OnActionBlocked();
	}
}

void AEnemyChar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		for (const FGameplayTag& Tag : ActionBlockedTags)
		{
			ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
		}
	}

	if (bRegisteredToEncounter && !IsDead())
	{
		if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>())
		{
			Encounter->UnregisterEnemy(this);
		}
		bRegisteredToEncounter = false;
	}

	Super::EndPlay(EndPlayReason);
}

void AEnemyChar::HandleDeath()
{
	AActor* Killer = GetLastDamageInstigator();
	Super::HandleDeath();

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	ASC->CancelAllAbilities();
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Enemy died"));
		}
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	CombatTarget.Reset();
	GetCharacterMovement()->DisableMovement();

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	OnEnemyDied();

	if (UAbilitySystemComponent* KillerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Killer))
	{
		if (!RACombat::IsSameTeam(KillerASC, ASC))
		{
			FGameplayEventData Payload;
			Payload.EventTag = RATags::Event_Rune_EnemyKill;
			Payload.Instigator = Killer;
			Payload.Target = this;
			Payload.EventMagnitude = 0.f;
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Killer, Payload.EventTag, Payload);
		}
	}

	SpawnDrops();
	if (bRegisteredToEncounter)
	{
		bRegisteredToEncounter = false;
		if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>())
		{
			Encounter->NotifyEnemyDied(this, Killer);
		}
	}
	if (DeathLifeSpan > 0.f && !IsActorBeingDestroyed())
	{
		SetLifeSpan(DeathLifeSpan);
	}
}

void AEnemyChar::OnActionBlockedTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		OnActionBlocked();
	}
}

void AEnemyChar::OnActionBlocked()
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		const FGameplayTagContainer AttackTags(RATags::Ability_EnemyAttack);
		ASC->CancelAbilities(&AttackTags);
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
}

void AEnemyChar::SpawnDrops()
{
	UWorld* World = GetWorld();
	if (!DropTable || !World)
	{
		return;
	}

	const FVector Feet = GetActorLocation() - FVector::UpVector * GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	TSubclassOf<ALootDropAct> LootClass = DropActorClass;
	if (!LootClass)
	{
		LootClass = ALootDropAct::StaticClass();
	}

	DropTable->ForeachRow<FEnemyDropRow>(TEXT("Enemy drops"), [&](const FName&, const FEnemyDropRow& Row)
	{
		if (!Row.ItemId.IsValid() || !(FMath::FRand() < Row.Chance))
		{
			return;
		}

		const int32 MinCount = FMath::Max(1, Row.MinCount);
		const int32 Count = FMath::RandRange(MinCount, FMath::Max(MinCount, Row.MaxCount));
		const FVector2D Offset = FMath::RandPointInCircle(DropScatterRadius);
		const FVector Location = Feet + FVector(Offset.X, Offset.Y, 0.0);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ALootDropAct* Drop = World->SpawnActor<ALootDropAct>(LootClass, Location, FRotator::ZeroRotator, SpawnParams))
		{
			Drop->InitializeDrop(Row.ItemId, Count);
		}
	});
}
