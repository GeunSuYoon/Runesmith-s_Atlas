#include "Enemy/EnemyHazardAct.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameplayEffect.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "RA.h"
#include "TimerManager.h"

AEnemyHazardAct::AEnemyHazardAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Area = CreateDefaultSubobject<USphereComponent>(TEXT("Area"));
	SetRootComponent(Area);
	Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Area->SetCollisionObjectType(ECC_WorldDynamic);
	Area->SetCollisionResponseToAllChannels(ECR_Ignore);
	Area->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Area->SetGenerateOverlapEvents(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Area);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEnemyHazardAct::InitializeHazard(UAbilitySystemComponent* InOwnerASC, const TArray<FEnemyAttackEffect>& InEffects, float InLifeSpanOverride)
{
	OwnerASC = InOwnerASC;
	Effects = InEffects;
	LifeSpanOverride = InLifeSpanOverride;
}

void AEnemyHazardAct::BeginPlay()
{
	Super::BeginPlay();
	if (IsActorBeingDestroyed())
	{
		return;
	}

	Area->SetSphereRadius(Radius);
	const float MeshScale = Radius * 2.f / MeshBaseSize;
	Mesh->SetRelativeScale3D(FVector(MeshScale, MeshScale, Mesh->GetRelativeScale3D().Z));
	SetLifeSpan(LifeSpanOverride > 0.f ? LifeSpanOverride : LifeSpan);

	OnHazardStarted();
	if (!IsActorBeingDestroyed())
	{
		Pulse();
	}
	if (!IsActorBeingDestroyed() && PulseInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(PulseTimer, this, &AEnemyHazardAct::Pulse, PulseInterval, true);
	}
}

void AEnemyHazardAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PulseTimer);
	Super::EndPlay(EndPlayReason);
}

void AEnemyHazardAct::Pulse()
{
	if (!OwnerASC.IsValid() || Effects.IsEmpty())
	{
		return;
	}

	TSet<AActor*> OverlappingActors;
	Area->GetOverlappingActors(OverlappingActors);

	int32 AppliedTargetCount = 0;
	for (AActor* Target : OverlappingActors)
	{
		if (IsActorBeingDestroyed())
		{
			break;
		}
		if (!IsValidHazardTarget(Target))
		{
			continue;
		}

		UAbilitySystemComponent* SourceASC = OwnerASC.Get();
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		Context.AddInstigator(SourceASC->GetAvatarActor(), this);

		bool bApplied = false;
		for (const FEnemyAttackEffect& Entry : Effects)
		{
			if (IsActorBeingDestroyed() || !IsValid(SourceASC) || !IsValid(TargetASC)
				|| SourceASC->HasMatchingGameplayTag(RATags::State_Dead)
				|| TargetASC->HasMatchingGameplayTag(RATags::State_Dead))
			{
				break;
			}

			const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(Entry.Effect, 1.f, Context);
			if (!Spec.IsValid())
			{
				continue;
			}

			for (const TPair<FGameplayTag, float>& Magnitude : Entry.SetByCallerMagnitudes)
			{
				Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
			}
			if (SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC).WasSuccessfullyApplied())
			{
				bApplied = true;
			}
		}

		if (bApplied)
		{
			++AppliedTargetCount;
			if (!IsActorBeingDestroyed() && IsValid(Target))
			{
				OnHazardApplied(Target);
			}
		}
	}

	UE_LOG(LogRA, VeryVerbose, TEXT("[EnemyAI] %s pulse applied effects to %d targets"), *GetName(), AppliedTargetCount);
}

bool AEnemyHazardAct::IsValidHazardTarget(AActor* Target) const
{
	const UAbilitySystemComponent* SourceASC = OwnerASC.Get();
	if (!SourceASC || !IsValid(Target) || !IsValid(SourceASC->GetAvatarActor())
		|| SourceASC->HasMatchingGameplayTag(RATags::State_Dead))
	{
		return false;
	}

	const UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	return RACombat::IsValidAttackTarget(SourceASC, TargetASC);
}
