#include "Enemy/EnemyChar.h"
#include "Framework/RAProfiling.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AI/EnemyAIC.h"
#include "Animation/EnemyAnimInst.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Widget/CombatHealthBarWdgt.h"
#include "Component/HitReactComp.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/EnemyDataRow.h"
#include "GAS/StatAttrSet.h"
#include "Data/EnemyDropRow.h"
#include "Subsystem/DungeonSubsys.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/RACombatUtils.h"
#include "GAS/RAGameplayTags.h"
#include "Item/LootDropAct.h"
#include "Subsystem/EnemyEncounterSubsys.h"
#include "Subsystem/CinematicSubsys.h"
#include "Subsystem/FeedbackSubsys.h"
#include "Subsystem/ObjectPoolSubsys.h"
#include "TimerManager.h"

AEnemyChar::AEnemyChar()
{
	AIControllerClass = AEnemyAIC::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	ActionBlockedTags.AddTag(RATags::State_Staggered);
	ActionBlockedTags.AddTag(RATags::Status_Stun);
	ActionBlockedTags.AddTag(RATags::Status_Knockback);
	ActionBlockedTags.AddTag(RATags::State_Dead);
	ActionBlockedTags.AddTag(RATags::State_HitRecovery);
	ActionBlockedTags.AddTag(RATags::State_Cinematic);

	HealthBarWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidget"));
	HealthBarWidget->SetupAttachment(GetRootComponent());
	HealthBarWidget->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarWidget->SetDrawAtDesiredSize(true);
	HealthBarWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthBarWidget->SetGenerateOverlapEvents(false);

	HeldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldMesh"));
	HeldMesh->SetupAttachment(GetMesh());
	HeldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldMesh->SetGenerateOverlapEvents(false);
	HeldMesh->SetCanEverAffectNavigation(false);
}

const FEnemyDataRow* AEnemyChar::GetEnemyData() const
{
	// EnemyData는 BP 기본값에서만 정하는 값이다. 레벨에 놓인 인스턴스가 예전 값(빈 테이블)을 들고 있어도
	// 같은 행을 읽도록 항상 클래스 기본 객체의 값을 쓴다.
	const AEnemyChar* Defaults = GetClass()->GetDefaultObject<AEnemyChar>();
	const FDataTableRowHandle& Handle = Defaults && !Defaults->EnemyData.IsNull() ? Defaults->EnemyData : EnemyData;
	return Handle.IsNull() ? nullptr : Handle.GetRow<FEnemyDataRow>(TEXT("AEnemyChar::EnemyData"));
}

void AEnemyChar::DieWithOwner()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (IsDead() || !ASC)
	{
		return;
	}
	bDiedWithOwner = true;
	ASC->SetNumericAttributeBase(UStatAttrSet::GetHealthAttribute(), 0.f);
}

FText AEnemyChar::GetEnemyDisplayName() const
{
	if (!DisplayName.IsEmpty())
	{
		return DisplayName;
	}
	FString ClassName = GetClass()->GetName();
	ClassName.RemoveFromEnd(TEXT("_C"));
	return FText::FromString(ClassName);
}

void AEnemyChar::ApplyEnemyData()
{
	const FEnemyDataRow* Data = GetEnemyData();
	if (!Data)
	{
		return;
	}

	DetectRadius = Data->DetectRadius;
	LoseTargetRadius = Data->LoseTargetRadius;
	AttackRange = Data->AttackRange;
	RetreatDistance = Data->RetreatDistance;
	KeepDistance = Data->KeepDistance;
	OrbitDistance = Data->OrbitDistance;
	OrbitAngleStep = Data->OrbitAngleStep;

	if (UHitReactComp* HitReact = GetHitReactComp())
	{
		HitReact->ApplyEnemyTuning(Data->StaggerDuration, Data->HitRecoveryDuration, Data->PushDistance, Data->PushDuration);
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->SetNumericAttributeBase(UStatAttrSet::GetMaxHealthAttribute(), Data->MaxHealth);
		ASC->SetNumericAttributeBase(UStatAttrSet::GetHealthAttribute(), Data->MaxHealth);
		ASC->SetNumericAttributeBase(UStatAttrSet::GetAttackPowerAttribute(), Data->AttackPower);
		ASC->SetNumericAttributeBase(UStatAttrSet::GetDamageReductionAttribute(), Data->DamageReduction);
		ASC->SetNumericAttributeBase(UStatAttrSet::GetMoveSpeedAttribute(), Data->MoveSpeed);
	}
}

float AEnemyChar::GetPositioningScale() const
{
	const UWorld* World = GetWorld();
	const UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	const UDungeonDefinitionDA* Definition = Dungeon ? Dungeon->GetDefinition() : nullptr;
	return Definition ? Definition->EnemyPositioningScale : 1.f;
}

bool AEnemyChar::CanAct() const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	return !IsDead() && ASC && !ASC->HasAnyMatchingGameplayTags(ActionBlockedTags);
}

void AEnemyChar::BeginPlay()
{
	RA_PROFILE_SCOPE(RA_EnemyBeginPlay);
	USkeletalMeshComponent* BodyMesh = GetMesh();

	// 적은 카메라를 막지 않는다: 플레이어 카메라 붐의 충돌 검사(ECC_Camera)가 적(특히 큰 보스)에 걸리면
	// 적이 카메라와 플레이어 사이로 들어올 때 카메라가 적 몸 안까지 순간 당겨진다(2026-12-12 사용자 보고).
	// 벽·바닥은 그대로 카메라를 당긴다. BP 컴포넌트 설정과 무관하게 적용되도록 BeginPlay에서 건다.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	if (BodyMesh)
	{
		BodyMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	if (BodyMesh && AnimSet.IdleAnimation && BodyMesh->GetAnimClass() != UEnemyAnimInst::StaticClass())
	{
		BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		BodyMesh->SetAnimInstanceClass(UEnemyAnimInst::StaticClass());
	}
	if (BodyMesh && HeldMesh && !HeldMeshSocket.IsNone())
	{
		HeldMesh->AttachToComponent(BodyMesh, FAttachmentTransformRules::KeepRelativeTransform, HeldMeshSocket);
	}

	// 풀 웜업으로 만든 적은 보관 위치에서 등록하지 않는다(풀에서 꺼낼 때 등록한다).
	UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>();
	if (Encounter && !UObjectPoolSubsys::IsWarmingUp(this))
	{
		Encounter->RegisterEnemy(this);
		bRegisteredToEncounter = true;
	}

	Super::BeginPlay();

	if (IsActorBeingDestroyed() || IsDead())
	{
		return;
	}

	ApplyEnemyData();

	if (HealthBarWidgetClass && !bIsBoss)
	{
		HealthBarWidget->SetRelativeLocation(FVector(0.f, 0.f, GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() + HealthBarHeight));
		HealthBarWidget->SetWidgetClass(HealthBarWidgetClass);
		HealthBarWidget->InitWidget();
		if (UCombatHealthBarWdgt* Bar = Cast<UCombatHealthBarWdgt>(HealthBarWidget->GetUserWidgetObject()))
		{
			Bar->SetTarget(this);
		}
	}
	else
	{
		HealthBarWidget->SetVisibility(false);
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	ActionBlockedTags.AddTag(RATags::State_Cinematic);
	for (const FGameplayTag& Tag : ActionBlockedTags)
	{
		ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &AEnemyChar::OnActionBlockedTagChanged);
	}
	if (!CanAct())
	{
		OnActionBlocked();
	}

	PlayedCinematics.Init(false, HealthCinematics.Num());
	if (HealthCinematics.Num() > 0)
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UStatAttrSet::GetHealthAttribute())
			.AddUObject(this, &AEnemyChar::OnHealthChangedForCinematic);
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
	RA_PROFILE_SCOPE(RA_EnemyDeath);
	AActor* Killer = bDiedWithOwner ? nullptr : GetLastDamageInstigator();
	Super::HandleDeath();
	HealthBarWidget->SetVisibility(false);
	UFeedbackSubsys::Play(this, DeathFeedback, GetActorLocation(), GetActorRotation());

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

	if (!bDiedWithOwner)
	{
		SpawnDrops();
	}
	if (bRegisteredToEncounter)
	{
		bRegisteredToEncounter = false;
		if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>())
		{
			Encounter->NotifyEnemyDied(this, Killer);
		}
	}

	// 소환한 적은 주인과 함께 죽는다 (2026-12-02 사용자 결정)
	TArray<TWeakObjectPtr<AEnemyChar>> Minions = MoveTemp(LinkedMinions);
	for (const TWeakObjectPtr<AEnemyChar>& Minion : Minions)
	{
		if (AEnemyChar* Enemy = Minion.Get(); Enemy && !Enemy->IsDead())
		{
			Enemy->DieWithOwner();
		}
	}
	if (DeathLifeSpan > 0.f && !IsActorBeingDestroyed())
	{
		// 풀이 있으면 지우지 않고 풀에 넣는다(2026-12-13).
		const UObjectPoolSubsys* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsys>();
		if (Pool && Pool->IsPoolingEnabled())
		{
			GetWorldTimerManager().SetTimer(DeathReleaseTimer, FTimerDelegate::CreateWeakLambda(this, [this]
			{
				UObjectPoolSubsys::ReleaseOrDestroy(this);
			}), DeathLifeSpan, false);
		}
		else
		{
			SetLifeSpan(DeathLifeSpan);
		}
	}
}

void AEnemyChar::OnPoolAcquired_Implementation()
{
	GetWorldTimerManager().ClearTimer(DeathReleaseTimer);
	const AEnemyChar* Defaults = GetClass()->GetDefaultObject<AEnemyChar>();

	ResetCombatStateForPool();
	ApplyEnemyData();

	bDropsEnabled = Defaults->bDropsEnabled;
	bDiedWithOwner = false;
	LinkedMinions.Reset();
	CombatTarget.Reset();
	PlayedCinematics.Init(false, HealthCinematics.Num());

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const UCapsuleComponent* DefaultCapsule = Defaults->GetCapsuleComponent();
	if (Capsule && DefaultCapsule)
	{
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, DefaultCapsule->GetCollisionResponseToChannel(ECC_Pawn));
		Capsule->SetCollisionResponseToChannel(ECC_Visibility, DefaultCapsule->GetCollisionResponseToChannel(ECC_Visibility));
	}
	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		BodyMesh->SetVisibility(true, true);
	}
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (HealthBarWidgetClass && !bIsBoss)
	{
		HealthBarWidget->SetVisibility(true);
		if (UCombatHealthBarWdgt* Bar = Cast<UCombatHealthBarWdgt>(HealthBarWidget->GetUserWidgetObject()))
		{
			Bar->SetTarget(this);
		}
	}

	if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>(); Encounter && !bRegisteredToEncounter)
	{
		Encounter->RegisterEnemy(this);
		bRegisteredToEncounter = true;
	}

	RestartAI();
	if (!CanAct())
	{
		OnActionBlocked();
	}
}

void AEnemyChar::OnPoolReleased_Implementation()
{
	GetWorldTimerManager().ClearTimer(DeathReleaseTimer);
	if (bRegisteredToEncounter)
	{
		if (UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>())
		{
			Encounter->UnregisterEnemy(this);
		}
		bRegisteredToEncounter = false;
	}
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->CancelAllAbilities();
	}
	StopAI();
	if (UHitReactComp* React = FindComponentByClass<UHitReactComp>())
	{
		React->ResetReactState();
	}
	if (UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		Anim->StopAllMontages(0.f);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	LinkedMinions.Reset();
}

void AEnemyChar::RestartAI()
{
	AAIController* AI = Cast<AAIController>(GetController());
	if (!AI)
	{
		SpawnDefaultController();
		return;
	}
	if (UBehaviorTree* Tree = GetBehaviorTree())
	{
		AI->RunBehaviorTree(Tree);
	}
}

void AEnemyChar::StopAI()
{
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Enemy pooled"));
		}
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	CombatTarget.Reset();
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
	RA_PROFILE_SCOPE(RA_EnemySpawnDrops);
	UWorld* World = GetWorld();
	if (!bDropsEnabled || !DropTable || !World)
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

void AEnemyChar::OnHealthChangedForCinematic(const FOnAttributeChangeData& Data)
{
	if (IsDead() || Data.NewValue <= 0.f || Data.NewValue >= Data.OldValue)
	{
		return;
	}
	const UStatAttrSet* Stats = GetStatAttrSet();
	const float MaxHealth = Stats ? Stats->GetMaxHealth() : 0.f;
	if (MaxHealth <= 0.f)
	{
		return;
	}
	const float Ratio = Data.NewValue / MaxHealth;
	for (int32 Index = 0; Index < HealthCinematics.Num(); ++Index)
	{
		if (PlayedCinematics.IsValidIndex(Index) && !PlayedCinematics[Index] && Ratio <= HealthCinematics[Index].HealthRatio)
		{
			PlayedCinematics[Index] = true;
			if (UCinematicSubsys* Cinematic = UCinematicSubsys::Get(this))
			{
				Cinematic->PlayEnemyCinematic(this, HealthCinematics[Index]);
			}
			return;
		}
	}
}
