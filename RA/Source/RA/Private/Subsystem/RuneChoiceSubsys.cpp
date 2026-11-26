#include "Subsystem/RuneChoiceSubsys.h"

#include "Component/RuneCombatComp.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/RuneChoicePoolDA.h"
#include "Data/RuneDefinitionDA.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/DungeonSubsys.h"

DEFINE_LOG_CATEGORY_STATIC(LogRuneChoice, Log, All);

void URuneChoiceSubsys::Deinitialize()
{
	PendingRequest = {};
	bHasPendingRequest = false;
	bChoiceStreamInitialized = false;
	OnRuneChoiceRequested.Clear();
	OnRuneChoiceResolved.Clear();
	Super::Deinitialize();
}

bool URuneChoiceSubsys::RequestRuneChoice(APawn* Chooser, const URuneChoicePoolDA* Pool, UObject* Source)
{
	if (bHasPendingRequest || !IsValid(Pool) || !IsValid(Chooser) || Chooser->GetWorld() != GetWorld())
	{
		return false;
	}

	const URuneCombatComp* RuneCombat = Chooser->FindComponentByClass<URuneCombatComp>();
	if (!RuneCombat)
	{
		return false;
	}

	EnsureChoiceStream();
	TArray<URuneDefinitionDA*> DrawnChoices;

	// 같은 Source가 건너뛰었던 후보가 있으면 새로 뽑지 않고 그대로 연다.
	TArray<TWeakObjectPtr<URuneDefinitionDA>> Remembered;
	if (Pool->bRememberSkippedChoices && Source && SkippedChoices.RemoveAndCopyValue(Source, Remembered))
	{
		const TMap<FName, int32>& Stacks = RuneCombat->GetRuneStacks();
		for (const TWeakObjectPtr<URuneDefinitionDA>& WeakRune : Remembered)
		{
			URuneDefinitionDA* Rune = WeakRune.Get();
			if (!Rune || (Pool->bExcludeMaxStacked && Stacks.FindRef(Rune->GetRuneId()) >= FMath::Max(Rune->MaxStack, 1)))
			{
				continue;
			}
			DrawnChoices.Add(Rune);
		}
	}
	if (DrawnChoices.IsEmpty())
	{
		Pool->DrawChoices(RuneCombat->GetRuneStacks(), ChoiceStream, DrawnChoices);
	}
	if (DrawnChoices.IsEmpty())
	{
		return false;
	}

	PendingRequest.Chooser = Chooser;
	PendingRequest.Source = Source;
	PendingRequest.Choices.Append(DrawnChoices);
	PendingRequest.bCanSkip = Pool->bCanSkip;
	bPendingRemembersSkipped = Pool->bRememberSkippedChoices;
	bHasPendingRequest = true;

	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 선택 요청: %s, 후보 %d개"), *GetNameSafe(Chooser), *GetNameSafe(Source), DrawnChoices.Num());
	// 구독자가 브로드캐스트 중에 요청을 확정하거나 건너뛸 수 있다.
	const FRuneChoiceRequest Request = PendingRequest;
	OnRuneChoiceRequested.Broadcast(Request);
	return true;
}

bool URuneChoiceSubsys::RequestCombatRewardChoice(APawn* Chooser, UObject* Source)
{
	const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>();
	const UDungeonDefinitionDA* Definition = Dungeon ? Dungeon->GetDefinition() : nullptr;
	return Definition && RequestRuneChoice(Chooser, Definition->RuneChoicePool, Source);
}

bool URuneChoiceSubsys::ConfirmRuneChoice(int32 ChoiceIndex)
{
	if (!bHasPendingRequest || !PendingRequest.Choices.IsValidIndex(ChoiceIndex))
	{
		return false;
	}

	APawn* Chooser = PendingRequest.Chooser.Get();
	URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;
	URuneDefinitionDA* Chosen = PendingRequest.Choices[ChoiceIndex];
	if (!IsValid(RuneCombat) || !IsValid(Chosen))
	{
		return false;
	}

	UObject* Source = PendingRequest.Source.Get();
	// 스택 갱신 중 GAS 콜백이 들어와도 같은 요청을 두 번 처리하지 않는다.
	PendingRequest.Choices.Reset();
	PendingRequest.bCanSkip = false;
	RuneCombat->AddRunTempRune(Chosen);
	PendingRequest = {};
	bHasPendingRequest = false;

	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 선택 확정: %s, 요청 %s"), *GetNameSafe(Chooser), *GetNameSafe(Chosen), *GetNameSafe(Source));
	OnRuneChoiceResolved.Broadcast(Source, Chosen);
	return true;
}

bool URuneChoiceSubsys::SkipRuneChoice()
{
	if (!bHasPendingRequest || !PendingRequest.bCanSkip)
	{
		return false;
	}

	UObject* Source = PendingRequest.Source.Get();
	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 선택 건너뜀: %s"), *GetNameSafe(PendingRequest.Chooser.Get()), *GetNameSafe(Source));
	if (bPendingRemembersSkipped && Source)
	{
		TArray<TWeakObjectPtr<URuneDefinitionDA>>& Saved = SkippedChoices.FindOrAdd(Source);
		Saved.Reset();
		for (URuneDefinitionDA* Rune : PendingRequest.Choices)
		{
			Saved.Add(Rune);
		}
	}
	PendingRequest = {};
	bHasPendingRequest = false;

	OnRuneChoiceResolved.Broadcast(Source, nullptr);
	return true;
}

void URuneChoiceSubsys::EnsureChoiceStream()
{
	const UDungeonSubsys* Dungeon = GetWorld()->GetSubsystem<UDungeonSubsys>();
	// 던전은 0을 무작위 시드 요청에 사용하며, 실제 출정에는 0이 아닌 값을 저장한다.
	const int32 RunSeed = Dungeon && Dungeon->GetDefinition() ? Dungeon->GetRunSeed() : 0;
	if (bChoiceStreamInitialized && ChoiceStreamRunSeed == RunSeed)
	{
		return;
	}

	if (RunSeed != 0)
	{
		ChoiceStream.Initialize(RunSeed);
	}
	else
	{
		ChoiceStream.GenerateNewSeed();
	}
	ChoiceStreamRunSeed = RunSeed;
	bChoiceStreamInitialized = true;
}
