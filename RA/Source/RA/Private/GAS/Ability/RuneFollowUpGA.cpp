#include "GAS/Ability/RuneFollowUpGA.h"

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GAS/RAGameplayTags.h"
#include "Rune/RuneEffectAct.h"
#include "TimerManager.h"

URuneFollowUpGA::URuneFollowUpGA()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	bRetriggerInstancedAbility = false;
	// 마지막 피해로 죽은 주인에게서 같은 실행 안에 나간 능력치 이벤트로 발동하지 않게 한다.
	ActivationBlockedTags.AddTag(RATags::State_Dead);
}

void URuneFollowUpGA::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	ActivationCount = 0;
	BoundASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (UAbilitySystemComponent* ASC = BoundASC.Get(); ASC && !ActivationResetEventTags.IsEmpty())
	{
		ActivationResetHandle = ASC->AddGameplayEventTagContainerDelegate(ActivationResetEventTags,
			FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &URuneFollowUpGA::OnActivationResetEvent));
	}

	Super::OnGiveAbility(ActorInfo, Spec);
}

void URuneFollowUpGA::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get(); ASC && ActivationResetHandle.IsValid())
	{
		ASC->RemoveGameplayEventTagContainerDelegate(ActivationResetEventTags, ActivationResetHandle);
	}
	ActivationResetHandle.Reset();
	BoundASC.Reset();

	Super::OnRemoveAbility(ActorInfo, Spec);
}

void URuneFollowUpGA::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const int32 Stack = GetAbilityLevel(Handle, ActorInfo);
	const float ActivationLimit = MaxActivations.GetValueAtLevel(Stack);
	UAbilitySystemComponent* ASC = BoundASC.Get();
	if (!ASC || (ActivationLimit > 0.f && ActivationCount >= ActivationLimit))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (TriggerEventData)
	{
		TriggerPayload.EventMagnitude = TriggerEventData->EventMagnitude;
		// 대기 중 공격자가 파괴될 수 있으므로 컨텍스트의 약한 참조에 보관한다.
		AActor* Instigator = const_cast<AActor*>(TriggerEventData->Instigator.Get());
		TriggerPayload.ContextHandle = FGameplayEffectContextHandle(new FGameplayEffectContext(Instigator, nullptr));
	}
	const float DelaySeconds = Delay.GetValueAtLevel(Stack);
	if (DelaySeconds <= 0.f)
	{
		ExecuteFollowUp();
		return;
	}

	UWorld* World = ASC->GetWorld();
	if (!World)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!DelayResetEventTags.IsEmpty())
	{
		DelayResetHandle = ASC->AddGameplayEventTagContainerDelegate(DelayResetEventTags,
			FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &URuneFollowUpGA::OnDelayResetEvent));
	}
	World->GetTimerManager().SetTimer(DelayTimerHandle, this, &URuneFollowUpGA::ExecuteFollowUp, DelaySeconds, false);
}

void URuneFollowUpGA::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		if (UWorld* World = ASC->GetWorld())
		{
			World->GetTimerManager().ClearTimer(DelayTimerHandle);
		}
		if (DelayResetHandle.IsValid())
		{
			ASC->RemoveGameplayEventTagContainerDelegate(DelayResetEventTags, DelayResetHandle);
		}
	}
	DelayResetHandle.Reset();
	TriggerPayload = FGameplayEventData();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void URuneFollowUpGA::ExecuteFollowUp()
{
	UAbilitySystemComponent* ASC = BoundASC.Get();
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!IsActive())
	{
		return;
	}
	if (!ASC || !IsValid(Avatar))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	++ActivationCount;

	FRuneEffectContext RuneContext;
	RuneContext.SourceASC = ASC;
	RuneContext.Rune = Cast<URuneDefinitionDA>(GetCurrentSourceObject());
	RuneContext.Stack = GetAbilityLevel();
	RuneContext.TargetActor = TriggerPayload.ContextHandle.GetInstigator();
	RuneContext.EventMagnitude = TriggerPayload.EventMagnitude;
	const float Scale = bScaleByEventMagnitude && RuneContext.EventMagnitude > 0.f ? RuneContext.EventMagnitude : 1.f;
	const FString ContextString = GetName();
	for (const FRuneSetByCaller& Value : SetByCallerValues)
	{
		if (Value.Tag.IsValid())
		{
			RuneContext.SetByCallerMagnitudes.Add(Value.Tag, Value.Value.GetValueAtLevel(RuneContext.Stack, &ContextString) * Scale);
		}
	}

	if (SelfEffect)
	{
		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		Context.AddSourceObject(RuneContext.Rune.Get());
		const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(SelfEffect, RuneContext.Stack, Context);
		if (Spec.IsValid())
		{
			for (const TPair<FGameplayTag, float>& Magnitude : RuneContext.SetByCallerMagnitudes)
			{
				Spec.Data->SetSetByCallerMagnitude(Magnitude.Key, Magnitude.Value);
			}
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	}

	if (IsActive() && IsValid(Avatar) && SpawnEffectActor)
	{
		const FTransform Transform(Avatar->GetActorRotation(), Avatar->GetActorLocation());
		ARuneEffectAct::SpawnRuneEffect(Avatar->GetWorld(), SpawnEffectActor, Transform, RuneContext);
	}
	if (IsActive())
	{
		OnFollowUpExecuted();
	}
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void URuneFollowUpGA::OnDelayResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload)
{
	UAbilitySystemComponent* ASC = BoundASC.Get();
	UWorld* World = ASC ? ASC->GetWorld() : nullptr;
	if (World && World->GetTimerManager().IsTimerActive(DelayTimerHandle))
	{
		const float DelaySeconds = Delay.GetValueAtLevel(GetAbilityLevel());
		World->GetTimerManager().SetTimer(DelayTimerHandle, this, &URuneFollowUpGA::ExecuteFollowUp, DelaySeconds, false);
	}
}

void URuneFollowUpGA::OnActivationResetEvent(FGameplayTag MatchingTag, const FGameplayEventData* Payload)
{
	ActivationCount = 0;
}
