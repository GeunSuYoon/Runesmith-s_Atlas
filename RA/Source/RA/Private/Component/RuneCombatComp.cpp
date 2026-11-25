#include "Component/RuneCombatComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Data/RuneDefinitionDA.h"
#include "GAS/RAGameplayTags.h"
#include "GameplayEffect.h"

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

void URuneCombatComp::AddRunTempRune(URuneDefinitionDA* Rune)
{
	if (Rune)
	{
		RunTempRunes.Add(Rune);
		RebuildStacks();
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
	}
	AppliedGrantedTags = NewGrantedTags;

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
	if (!SourceASC || !HookEffect.Effect)
	{
		return false;
	}

	UAbilitySystemComponent* TargetASC = nullptr;
	if (HookEffect.Target == ERuneEffectTarget::Self)
	{
		TargetASC = SourceASC;
	}
	else if (const AActor* TargetActor = Payload.Target.Get())
	{
		TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TargetActor));
	}
	if (!TargetASC)
	{
		return false;
	}

	if (!HookEffect.TargetTagRequirements.IsEmpty() && !HookEffect.TargetTagRequirements.RequirementsMet(TargetASC->GetOwnedGameplayTags()))
	{
		return false;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(&Rune);
	const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(HookEffect.Effect, (float)Stack, Context);
	if (!Spec.IsValid())
	{
		return false;
	}

	const float Scale = (HookEffect.bScaleByEventMagnitude && Payload.EventMagnitude > 0.f) ? Payload.EventMagnitude : 1.f;
	const FString ContextString = FString::Printf(TEXT("%s SetByCaller"), *Rune.GetName());
	for (const FRuneSetByCaller& Value : HookEffect.SetByCallerValues)
	{
		if (Value.Tag.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(Value.Tag, Value.Value.GetValueAtLevel((float)Stack, &ContextString) * Scale);
		}
	}
	Spec.Data->AppendDynamicAssetTags(HookEffect.DynamicAssetTags);

	SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);

	if (bLogActivation)
	{
		UE_LOG(LogRune, Log, TEXT("룬 발동: %s ×%d  훅 %s → %s  GE %s"), *Rune.GetName(), Stack, *HookEffect.HookEvent.ToString(),
			*GetNameSafe(TargetASC->GetOwner()), *GetNameSafe(HookEffect.Effect));
	}
	return true;
}

void URuneCombatComp::RefreshStackGrants(UAbilitySystemComponent* ASC)
{
	// T009: 헤더 계약대로 구현한다.
}

void URuneCombatComp::RemoveStackGrants(UAbilitySystemComponent* ASC)
{
	// T009: 헤더 계약대로 구현한다.
}
