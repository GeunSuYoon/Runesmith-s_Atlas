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
	PendingPool = nullptr;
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
	Pool->DrawChoices(RuneCombat->GetRuneStacks(), ChoiceStream, DrawnChoices);
	if (DrawnChoices.IsEmpty())
	{
		return false;
	}

	PendingRequest.Chooser = Chooser;
	PendingRequest.Source = Source;
	PendingRequest.Choices.Append(DrawnChoices);
	PendingRequest.RerollsRemaining = GetRerollsRemaining();
	PendingRequest.RerollsMax = GetRerollsMax();
	PendingPool = Pool;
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

	if (!RuneCombat->HasFreeTempSocket())
	{
		return false;
	}

	UObject* Source = PendingRequest.Source.Get();
	// 스택 갱신 중 GAS 콜백이 들어와도 같은 요청을 두 번 처리하지 않는다.
	PendingRequest.Choices.Reset();
	RuneCombat->AddRunTempRune(Chosen);
	PendingRequest = {};
	PendingPool = nullptr;
	bHasPendingRequest = false;

	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 선택 확정: %s, 요청 %s"), *GetNameSafe(Chooser), *GetNameSafe(Chosen), *GetNameSafe(Source));
	OnRuneChoiceResolved.Broadcast(Source, Chosen);
	return true;
}

bool URuneChoiceSubsys::ConfirmRuneChoiceReplacing(int32 ChoiceIndex, int32 ReplaceIndex)
{
	if (!bHasPendingRequest || !PendingRequest.Choices.IsValidIndex(ChoiceIndex))
	{
		return false;
	}

	APawn* Chooser = PendingRequest.Chooser.Get();
	URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;
	URuneDefinitionDA* Chosen = PendingRequest.Choices[ChoiceIndex];
	if (!IsValid(RuneCombat) || !IsValid(Chosen) || !RuneCombat->GetRunTempRunes().IsValidIndex(ReplaceIndex))
	{
		return false;
	}

	UObject* Source = PendingRequest.Source.Get();
	URuneDefinitionDA* Removed = RuneCombat->GetRunTempRunes()[ReplaceIndex];
	PendingRequest.Choices.Reset();
	RuneCombat->ReplaceRunTempRune(ReplaceIndex, Chosen);
	PendingRequest = {};
	PendingPool = nullptr;
	bHasPendingRequest = false;

	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 교체 확정: %s → %s, 요청 %s"), *GetNameSafe(Chooser), *GetNameSafe(Removed), *GetNameSafe(Chosen), *GetNameSafe(Source));
	OnRuneChoiceResolved.Broadcast(Source, Chosen);
	return true;
}

bool URuneChoiceSubsys::CancelRuneChoice()
{
	if (!bHasPendingRequest || !IsTempSocketFull())
	{
		return false;
	}

	UObject* Source = PendingRequest.Source.Get();
	PendingRequest = {};
	PendingPool = nullptr;
	bHasPendingRequest = false;

	UE_LOG(LogRuneChoice, Log, TEXT("룬 선택 취소(소켓 가득): 요청 %s"), *GetNameSafe(Source));
	OnRuneChoiceResolved.Broadcast(Source, nullptr);
	return true;
}

bool URuneChoiceSubsys::IsTempSocketFull() const
{
	const APawn* Chooser = PendingRequest.Chooser.Get();
	const URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;
	return bHasPendingRequest && RuneCombat && !RuneCombat->HasFreeTempSocket();
}

bool URuneChoiceSubsys::RerollRuneChoice()
{
	const APawn* Chooser = PendingRequest.Chooser.Get();
	const URuneCombatComp* RuneCombat = Chooser ? Chooser->FindComponentByClass<URuneCombatComp>() : nullptr;
	if (!bHasPendingRequest || !PendingPool || !RuneCombat || GetRerollsRemaining() <= 0)
	{
		return false;
	}

	EnsureChoiceStream();
	TArray<URuneDefinitionDA*> Shown;
	for (URuneDefinitionDA* Rune : PendingRequest.Choices)
	{
		Shown.Add(Rune);
	}
	TArray<URuneDefinitionDA*> NewChoices;
	PendingPool->DrawChoices(RuneCombat->GetRuneStacks(), ChoiceStream, NewChoices, Shown);
	if (NewChoices.IsEmpty())
	{
		UE_LOG(LogRuneChoice, Log, TEXT("리롤 불가: 지금 후보 말고 뽑을 룬이 없습니다."));
		return false;
	}

	++RerollsUsed;
	PendingRequest.Choices.Reset();
	PendingRequest.Choices.Append(NewChoices);
	PendingRequest.RerollsRemaining = GetRerollsRemaining();
	PendingRequest.RerollsMax = GetRerollsMax();
	UE_LOG(LogRuneChoice, Log, TEXT("%s 룬 선택 리롤: 후보 %d개, 남은 리롤 %d"), *GetNameSafe(Chooser), NewChoices.Num(), PendingRequest.RerollsRemaining);
	return true;
}

int32 URuneChoiceSubsys::GetRerollsRemaining() const
{
	return FMath::Max(GetRerollsMax() - RerollsUsed, 0);
}

int32 URuneChoiceSubsys::GetRerollsMax() const
{
	const UDungeonSubsys* Dungeon = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	const UDungeonDefinitionDA* Definition = Dungeon ? Dungeon->GetDefinition() : nullptr;
	return Definition ? FMath::Max(Definition->RuneChoiceRerolls, 0) : 0;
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
