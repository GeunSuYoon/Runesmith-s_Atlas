#include "Component/RuneCombatComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Data/RuneDefinitionDA.h"
#include "GAS/RAGameplayTags.h"
#include "GameplayEffect.h"
#include "Rune/RuneEffectAct.h"

DEFINE_LOG_CATEGORY_STATIC(LogRune, Log, All);

URuneCombatComp::URuneCombatComp()
{
	PrimaryComponentTick.bCanEverTick = false;

	HookEventTags.AddTag(RATags::Event_Rune_BasicHit);
	HookEventTags.AddTag(RATags::Event_Rune_ComboFinisherHit);
	HookEventTags.AddTag(RATags::Event_Rune_RoomEnter);
	HookEventTags.AddTag(RATags::Event_Rune_EnemyKill);
}

void URuneCombatComp::BeginPlay()
{
	Super::BeginPlay();

	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		BoundASC = ASC;
		HookDelegateHandle = ASC->AddGameplayEventTagContainerDelegate(HookEventTags,
			FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &URuneCombatComp::OnHookEvent));
	}
	else
	{
		UE_LOG(LogRune, Warning, TEXT("%s: 주인에게 AbilitySystemComponent가 없어 룬 훅을 들을 수 없습니다."), *GetNameSafe(GetOwner()));
	}

	RebuildStacks();
}

void URuneCombatComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->RemoveGameplayEventTagContainerDelegate(HookEventTags, HookDelegateHandle);
		ASC->RemoveLooseGameplayTags(AppliedGrantedTags);
	}
	RemoveStackGrants(BoundASC.Get());
	AppliedGrantedTags.Reset();
	BoundASC.Reset();

	Super::EndPlay(EndPlayReason);
}

UAbilitySystemComponent* URuneCombatComp::GetOwnerASC() const
{
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
}

void URuneCombatComp::SetBaseRunes(const TArray<URuneDefinitionDA*>& NewBaseRunes)
{
	BaseRunes.Reset();
	for (URuneDefinitionDA* Rune : NewBaseRunes)
	{
		BaseRunes.Add(Rune);
	}
	RebuildStacks();
}

bool URuneCombatComp::AddRunTempRune(URuneDefinitionDA* Rune)
{
	if (!Rune || !HasFreeTempSocket())
	{
		return false;
	}
	RunTempRunes.Add(Rune);
	RebuildStacks();
	return true;
}

bool URuneCombatComp::ReplaceRunTempRune(int32 Index, URuneDefinitionDA* Rune)
{
	if (!Rune || !RunTempRunes.IsValidIndex(Index))
	{
		return false;
	}
	RunTempRunes[Index] = Rune;
	RebuildStacks();
	return true;
}

void URuneCombatComp::SetTempRuneCapacity(int32 Capacity)
{
	TempRuneCapacity = Capacity;
	if (Capacity >= 0 && RunTempRunes.Num() > Capacity)
	{
		RunTempRunes.SetNum(Capacity);
		RebuildStacks();
	}
	else
	{
		// 스택은 그대로지만 소켓 표시(UWeaponSocketWdgt)가 칸 수를 다시 그리도록 알린다.
		OnRuneStacksChanged.Broadcast();
	}
}

void URuneCombatComp::ClearRunTempRunes()
{
	if (RunTempRunes.Num() > 0)
	{
		RunTempRunes.Reset();
		RebuildStacks();
	}
}

int32 URuneCombatComp::GetStackCount(FName RuneId) const
{
	const int32* Found = RuneStacks.Find(RuneId);
	return Found ? *Found : 0;
}

TArray<URuneDefinitionDA*> URuneCombatComp::GetBaseRunes() const
{
	TArray<URuneDefinitionDA*> Result;
	for (URuneDefinitionDA* Rune : BaseRunes)
	{
		Result.Add(Rune);
	}
	return Result;
}

TArray<URuneDefinitionDA*> URuneCombatComp::GetRunTempRunes() const
{
	TArray<URuneDefinitionDA*> Result;
	for (URuneDefinitionDA* Rune : RunTempRunes)
	{
		Result.Add(Rune);
	}
	return Result;
}

void URuneCombatComp::RebuildStacks()
{
	// 영구 + 임시를 룬 ID로 센다.
	RuneStacks.Reset();
	RuneDefinitions.Reset();
	auto Count = [this](const TArray<TObjectPtr<URuneDefinitionDA>>& Runes)
	{
		for (URuneDefinitionDA* Rune : Runes)
		{
			if (Rune)
			{
				RuneStacks.FindOrAdd(Rune->GetRuneId())++;
				RuneDefinitions.Add(Rune->GetRuneId(), Rune);
			}
		}
	};
	Count(BaseRunes);
	Count(RunTempRunes);

	FGameplayTagContainer NewGrantedTags;
	for (TPair<FName, int32>& Pair : RuneStacks)
	{
		const URuneDefinitionDA* Rune = RuneDefinitions.FindRef(Pair.Key);
		Pair.Value = FMath::Clamp(Pair.Value, 1, FMath::Max(Rune->MaxStack, 1));
		if (const FRuneStackLevel* Level = Rune->GetStackLevel(Pair.Value))
		{
			NewGrantedTags.AppendTags(Level->GrantedTags);
		}
	}

	// 중첩 태그를 새로 계산한 값으로 바꾼다.
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		ASC->RemoveLooseGameplayTags(AppliedGrantedTags);
		ASC->AddLooseGameplayTags(NewGrantedTags);
		AppliedGrantedTags = NewGrantedTags;
		RefreshStackGrants(ASC);
	}

	if (bLogActivation)
	{
		FString Summary;
		for (const TPair<FName, int32>& Pair : RuneStacks)
		{
			Summary += FString::Printf(TEXT("%s×%d "), *Pair.Key.ToString(), Pair.Value);
		}
		UE_LOG(LogRune, Log, TEXT("%s 룬 스택: %s"), *GetNameSafe(GetOwner()), Summary.IsEmpty() ? TEXT("(없음)") : *Summary);
	}

	OnRuneStacksChanged.Broadcast();
}

void URuneCombatComp::OnHookEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload)
{
	if (!Payload)
	{
		return;
	}

	// 처리 중 스택이 바뀌어도 안전하도록 복사해서 돈다.
	const TMap<FName, int32> StacksSnapshot = RuneStacks;
	for (const TPair<FName, int32>& Pair : StacksSnapshot)
	{
		const URuneDefinitionDA* Rune = RuneDefinitions.FindRef(Pair.Key);
		if (Rune && Pair.Value > 0)
		{
			HandleRuneHook(*Rune, Pair.Value, MatchingTag, *Payload);
		}
	}
}

void URuneCombatComp::HandleRuneHook(const URuneDefinitionDA& Rune, int32 Stack, const FGameplayTag& HookTag, const FGameplayEventData& Payload)
{
	for (const FRuneHookEffect& HookEffect : Rune.HookEffects)
	{
		const bool bHookMatches = HookEffect.HookEvent.IsValid() && HookTag.MatchesTagExact(HookEffect.HookEvent);
		const bool bStackMatches = Stack >= HookEffect.MinStack && (HookEffect.MaxStack <= 0 || Stack <= HookEffect.MaxStack);
		if (bHookMatches && bStackMatches)
		{
			ApplyHookEffect(Rune, Stack, HookEffect, Payload);
		}
	}
}

bool URuneCombatComp::ApplyHookEffect(const URuneDefinitionDA& Rune, int32 Stack, const FRuneHookEffect& HookEffect, const FGameplayEventData& Payload)
{
	UAbilitySystemComponent* SourceASC = GetOwnerASC();
	if (!SourceASC || !HookEffect.SourceTagRequirements.RequirementsMet(SourceASC->GetOwnedGameplayTags()))
	{
		return false;
	}

	AActor* HookTarget = const_cast<AActor*>(Payload.Target.Get());
	UAbilitySystemComponent* HookTargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HookTarget);
	if (!HookEffect.TargetTagRequirements.IsEmpty()
		&& (!HookTargetASC || !HookEffect.TargetTagRequirements.RequirementsMet(HookTargetASC->GetOwnedGameplayTags())))
	{
		return false;
	}

	FRuneEffectContext RuneContext;
	RuneContext.SourceASC = SourceASC;
	RuneContext.Rune = const_cast<URuneDefinitionDA*>(&Rune);
	RuneContext.Stack = Stack;
	RuneContext.TargetActor = HookTarget;
	RuneContext.EventMagnitude = Payload.EventMagnitude;

	const float Scale = HookEffect.bScaleByEventMagnitude && Payload.EventMagnitude > 0.f ? Payload.EventMagnitude : 1.f;
	const FString ContextString = Rune.GetName();
	for (const FRuneSetByCaller& Value : HookEffect.SetByCallerValues)
	{
		if (Value.Tag.IsValid())
		{
			RuneContext.SetByCallerMagnitudes.Add(Value.Tag, Value.Value.GetValueAtLevel(Stack, &ContextString) * Scale);
		}
	}

	bool bAppliedEffect = false;
	UAbilitySystemComponent* TargetASC = HookEffect.Target == ERuneEffectTarget::Self ? SourceASC : HookTargetASC;
	if (HookEffect.Effect && TargetASC)
	{
		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		Context.AddSourceObject(&Rune);
		const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(HookEffect.Effect, Stack, Context);
		if (Spec.IsValid())
		{
			for (const TPair<FGameplayTag, float>& Magnitude : RuneContext.SetByCallerMagnitudes)
			{
				Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
			}
			Spec.Data->AppendDynamicAssetTags(HookEffect.DynamicAssetTags);
			bAppliedEffect = SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC).WasSuccessfullyApplied();
		}
	}

	const AActor* Owner = GetOwner();
	const bool bSpawnAtTarget = HookEffect.SpawnAt == ERuneSpawnLocation::HookTarget;
	ARuneEffectAct* SpawnedEffect = nullptr;
	if (HookEffect.SpawnEffectActor && IsValid(Owner) && (!bSpawnAtTarget || IsValid(HookTarget)))
	{
		const FVector OwnerLocation = Owner->GetActorLocation();
		const FVector Location = bSpawnAtTarget ? HookTarget->GetActorLocation() : OwnerLocation;
		FRotator Rotation = Owner->GetActorRotation();
		if (bSpawnAtTarget)
		{
			FVector Direction = Location - OwnerLocation;
			Direction.Z = 0.f;
			Rotation = Direction.IsNearlyZero() ? FRotator(0.f, Rotation.Yaw, 0.f) : Direction.Rotation();
		}
		SpawnedEffect = ARuneEffectAct::SpawnRuneEffect(GetWorld(), HookEffect.SpawnEffectActor, FTransform(Rotation, Location), RuneContext);
	}

	if (bLogActivation && (bAppliedEffect || SpawnedEffect))
	{
		UE_LOG(LogRune, Log, TEXT("룬 발동: %s ×%d  훅 %s → %s  GE %s  효과 액터 %s"), *Rune.GetName(), Stack, *HookEffect.HookEvent.ToString(),
			*GetNameSafe(bAppliedEffect ? TargetASC->GetOwner() : HookTarget), *GetNameSafe(bAppliedEffect ? HookEffect.Effect.Get() : nullptr),
			*GetNameSafe(SpawnedEffect ? HookEffect.SpawnEffectActor.Get() : nullptr));
	}
	return bAppliedEffect || SpawnedEffect;
}

void URuneCombatComp::RefreshStackGrants(UAbilitySystemComponent* ASC)
{
	// 사라졌거나 중첩 수가 바뀐 룬의 부여분만 뗀다.
	for (auto It = StackGrants.CreateIterator(); It; ++It)
	{
		const int32* CurrentStack = RuneStacks.Find(It.Key());
		if (!CurrentStack || *CurrentStack != It.Value().Stack)
		{
			RemoveRuneGrant(ASC, It.Value());
			It.RemoveCurrent();
		}
	}

	for (const TPair<FName, int32>& Pair : RuneStacks)
	{
		if (StackGrants.Contains(Pair.Key))
		{
			continue;
		}

		URuneDefinitionDA* Rune = RuneDefinitions.FindRef(Pair.Key);
		const int32 Stack = Pair.Value;
		FRuneStackGrant& Grant = StackGrants.Add(Pair.Key);
		Grant.Stack = Stack;
		const FRuneStackLevel* Level = Rune->GetStackLevel(Stack);
		if (!Level)
		{
			continue;
		}

		const FString ContextString = Rune->GetName();
		for (const FRunePassiveEffect& Passive : Level->GrantedEffects)
		{
			if (!Passive.Effect)
			{
				continue;
			}

			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			Context.AddSourceObject(Rune);
			const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(Passive.Effect, Stack, Context);
			if (!Spec.IsValid())
			{
				continue;
			}
			for (const FRuneSetByCaller& Value : Passive.SetByCallerValues)
			{
				if (Value.Tag.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(Value.Tag, Value.Value.GetValueAtLevel(Stack, &ContextString));
				}
			}

			const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			if (Handle.IsValid())
			{
				Grant.Effects.Add(Handle);
			}
		}

		for (const TSubclassOf<UGameplayAbility>& AbilityClass : Level->GrantedAbilities)
		{
			if (AbilityClass)
			{
				const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(AbilityClass, Stack, INDEX_NONE, Rune));
				if (Handle.IsValid())
				{
					Grant.Abilities.Add(Handle);
				}
			}
		}
	}
}

void URuneCombatComp::RemoveStackGrants(UAbilitySystemComponent* ASC)
{
	for (TPair<FName, FRuneStackGrant>& Pair : StackGrants)
	{
		RemoveRuneGrant(ASC, Pair.Value);
	}
	StackGrants.Reset();
}

void URuneCombatComp::RemoveRuneGrant(UAbilitySystemComponent* ASC, FRuneStackGrant& Grant)
{
	if (ASC)
	{
		for (const FGameplayAbilitySpecHandle& Handle : Grant.Abilities)
		{
			ASC->ClearAbility(Handle);
		}
		for (const FActiveGameplayEffectHandle& Handle : Grant.Effects)
		{
			ASC->RemoveActiveGameplayEffect(Handle);
		}
	}
	Grant.Abilities.Reset();
	Grant.Effects.Reset();
}
