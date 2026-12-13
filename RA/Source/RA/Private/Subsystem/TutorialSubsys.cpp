#include "Subsystem/TutorialSubsys.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Component/InventoryComp.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GAS/RAGameplayTags.h"
#include "Subsystem/ExpeditionSubsys.h"

DEFINE_LOG_CATEGORY_STATIC(LogTutorial, Log, All);

namespace
{
	bool IsTutorialInputTag(FGameplayTag Tag)
	{
		return Tag == RATags::Tutorial_Move || Tag == RATags::Tutorial_Dodge || Tag == RATags::Tutorial_Interact
			|| Tag == RATags::Tutorial_Map || Tag == RATags::Tutorial_QuickSlot;
	}
}

bool UTutorialSubsys::StartTutorial(UTutorialDefinitionDA* Definition, APawn* Pawn)
{
	if (!IsValid(Definition) || !IsValid(Pawn) || Pawn->GetWorld() != GetWorld()
		|| Definition->Steps.IsEmpty() || IsTutorialActive() || IsTutorialCompleted(this))
	{
		return false;
	}

	ActiveDefinition = Definition;
	TutorialPawn = Pawn;

	const TSharedRef<FDelegateHandle> RemovalHandle = MakeShared<FDelegateHandle>();
	*RemovalHandle = GetWorld()->AddOnActorRemovedFromWorldHandler(
		FOnActorRemovedFromWorld::FDelegate::CreateWeakLambda(this, [this, Pawn, RemovalHandle](AActor* RemovedActor)
		{
			if (RemovedActor != Pawn)
			{
				return;
			}

			// 핸들러를 지우면 이 람다(캡처한 this 포함)가 그 자리에서 해제된다. 필요한 값을 먼저 꺼내 둔다.
			UTutorialSubsys* Self = this;
			const FDelegateHandle Handle = *RemovalHandle;
			Self->GetWorld()->RemoveOnActorRemovedFromWorldHandler(Handle);
			if (Self->TutorialPawn.Get(true) == RemovedActor)
			{
				Self->UnbindPawnEvents();
				Self->ActiveDefinition = nullptr;
				Self->StepIndex = 0;
				Self->StepProgress = 0;
				Self->OnTutorialChanged.Broadcast();
			}
		}));

	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn))
	{
		for (const FTutorialStep& Step : Definition->Steps)
		{
			if (Step.CompleteEvent.IsValid() && !IsTutorialInputTag(Step.CompleteEvent))
			{
				BoundEventTags.AddTag(Step.CompleteEvent);
			}
		}
		if (!BoundEventTags.IsEmpty())
		{
			BoundASC = ASC;
			GameplayEventHandle = ASC->AddGameplayEventTagContainerDelegate(BoundEventTags,
				FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UTutorialSubsys::HandleGameplayEvent));
		}
	}

	UE_LOG(LogTutorial, Log, TEXT("Started tutorial %s"), *GetNameSafe(Definition));
	StartStep(0);
	return true;
}

void UTutorialSubsys::NotifyTutorialEvent(FGameplayTag EventTag)
{
	if (!IsTutorialActive() || !TutorialPawn.IsValid() || !EventTag.IsValid())
	{
		return;
	}

	const FTutorialStep& Step = ActiveDefinition->Steps[StepIndex];
	if (EventTag != Step.CompleteEvent)
	{
		return;
	}

	if (++StepProgress < Step.RequiredCount)
	{
		OnTutorialChanged.Broadcast();
	}
	else if (ActiveDefinition->Steps.IsValidIndex(StepIndex + 1))
	{
		StartStep(StepIndex + 1);
	}
	else
	{
		FinishTutorial(false);
	}
}

void UTutorialSubsys::SkipTutorial()
{
	if (IsTutorialActive() && TutorialPawn.IsValid())
	{
		FinishTutorial(true);
	}
}

int32 UTutorialSubsys::GetNumSteps() const
{
	return ActiveDefinition ? ActiveDefinition->Steps.Num() : 0;
}

bool UTutorialSubsys::GetCurrentStep(FTutorialStep& OutStep) const
{
	if (!ActiveDefinition || !ActiveDefinition->Steps.IsValidIndex(StepIndex))
	{
		return false;
	}

	OutStep = ActiveDefinition->Steps[StepIndex];
	return true;
}

bool UTutorialSubsys::IsTutorialCompleted(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UExpeditionSubsys* Expedition = GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	return Expedition && Expedition->GetTownState().bTutorialCompleted;
}

void UTutorialSubsys::Deinitialize()
{
	UnbindPawnEvents();
	ActiveDefinition = nullptr;
	Super::Deinitialize();
}

void UTutorialSubsys::StartStep(int32 NewIndex)
{
	StepIndex = NewIndex;
	StepProgress = 0;
	UE_LOG(LogTutorial, Log, TEXT("Tutorial step %d of %d"), StepIndex + 1, GetNumSteps());

	APawn* Pawn = TutorialPawn.Get();
	if (UInventoryComp* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComp>() : nullptr)
	{
		const TArray<FItemStack> GrantItems = ActiveDefinition->Steps[StepIndex].GrantItems;
		for (const FItemStack& Stack : GrantItems)
		{
			Inventory->AddItemToQuickSlot(Stack.ItemId, Stack.Count);
		}
	}
	OnTutorialChanged.Broadcast();
}

void UTutorialSubsys::FinishTutorial(bool bSkipped)
{
	UnbindPawnEvents();
	ActiveDefinition = nullptr;
	StepIndex = 0;
	StepProgress = 0;

	if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
	{
		if (UExpeditionSubsys* Expedition = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			Expedition->GetMutableTownState().bTutorialCompleted = true;
			Expedition->NotifyTownStateChanged();
		}
	}

	UE_LOG(LogTutorial, Log, TEXT("Finished tutorial (Skipped=%d)"), bSkipped);
	OnTutorialChanged.Broadcast();
	OnTutorialFinished.Broadcast(bSkipped);
}

void UTutorialSubsys::HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
	NotifyTutorialEvent(EventTag);
}

void UTutorialSubsys::UnbindPawnEvents()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->RemoveGameplayEventTagContainerDelegate(BoundEventTags, GameplayEventHandle);
	}
	GameplayEventHandle.Reset();
	BoundASC.Reset();
	BoundEventTags.Reset();
	TutorialPawn.Reset();
}
