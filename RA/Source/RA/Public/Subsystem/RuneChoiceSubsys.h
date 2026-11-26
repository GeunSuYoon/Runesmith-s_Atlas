#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RuneChoiceSubsys.generated.h"

class APawn;
class URuneChoicePoolDA;
class URuneDefinitionDA;

/** 진행 중인 3지선다 하나 */
USTRUCT(BlueprintType)
struct RA_API FRuneChoiceRequest
{
	GENERATED_BODY()

	/** 고르는 폰 (URuneCombatComp를 가진 플레이어) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	TWeakObjectPtr<APawn> Chooser;

	/** 요청한 쪽 (룬 성소 액터, 전투 보상 지점 등). 결과를 받을 때 자기 요청인지 확인한다. */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	TWeakObjectPtr<UObject> Source;

	/** 뽑힌 후보 (보통 3개) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	TArray<TObjectPtr<URuneDefinitionDA>> Choices;

	/** 고르지 않고 닫을 수 있는지 (풀의 bCanSkip) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	bool bCanSkip = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRuneChoiceRequestedSignature, const FRuneChoiceRequest&, Request);
/** Chosen이 nullptr이면 고르지 않고 닫았다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRuneChoiceResolvedSignature, UObject*, Source, URuneDefinitionDA*, Chosen);

/**
 * 임시 룬 3지선다 (M2-1). 룬 성소와 전투 보상이 요청하고, ARAPC가 선택 위젯을 띄운다.
 * 한 번에 하나만 진행한다.
 *
 * 동작 계약
 * - RequestRuneChoice: 진행 중인 요청이 있거나, Pool·Chooser가 없거나, Chooser에 URuneCombatComp가 없거나,
 *   뽑힌 후보가 0개면 false. 아니면 Pool->DrawChoices(Chooser의 GetRuneStacks, ChoiceStream)로 후보를 뽑아
 *   PendingRequest에 두고 OnRuneChoiceRequested를 브로드캐스트한 뒤 true.
 * - ChoiceStream: 처음 요청할 때(또는 UDungeonSubsys::OnDungeonBuilt 때) UDungeonSubsys::GetRunSeed()로 초기화한다.
 *   같은 RunSeed면 같은 요청 순서에서 같은 후보가 나온다(README 1장 "룬 성소 보상은 RunSeed").
 * - RequestCombatRewardChoice: 전투 보상 진입점(M2-4에서 부른다). 현재 던전 정의(UDungeonSubsys::GetDefinition)의
 *   RuneChoicePool로 RequestRuneChoice를 부른다. 풀이 없으면 false.
 * - ConfirmRuneChoice(Index): 진행 중 요청의 후보 Index를 Chooser의 URuneCombatComp::AddRunTempRune으로 더하고,
 *   요청을 비운 뒤 OnRuneChoiceResolved(Source, 룬)를 브로드캐스트한다. 범위 밖이면 false.
 *   (무기 소켓 수 제한은 M2-2에서 여기에 더한다.)
 * - SkipRuneChoice: bCanSkip일 때만. 요청을 비우고 OnRuneChoiceResolved(Source, nullptr).
 *   풀의 bRememberSkippedChoices면 그 후보를 Source별로 기억하고, 같은 Source의 다음 RequestRuneChoice는 새로 뽑지 않고 그 후보를 연다
 *   (그사이 최대 중첩이 된 룬은 bExcludeMaxStacked면 빼고, 남은 후보가 없으면 새로 뽑는다).
 * - Deinitialize·레벨 이동 때 진행 중인 요청은 버린다(브로드캐스트하지 않는다).
 */
UCLASS()
class RA_API URuneChoiceSubsys : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** 3지선다를 연다. 계약은 클래스 주석 */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool RequestRuneChoice(APawn* Chooser, const URuneChoicePoolDA* Pool, UObject* Source);

	/** 전투 보상 3지선다 (M2-4가 부른다). 현재 던전의 RuneChoicePool을 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool RequestCombatRewardChoice(APawn* Chooser, UObject* Source);

	/** 후보 하나를 고른다. */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool ConfirmRuneChoice(int32 ChoiceIndex);

	/** 고르지 않고 닫는다 (bCanSkip일 때만). */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool SkipRuneChoice();

	UFUNCTION(BlueprintPure, Category = "Rune Choice")
	bool HasPendingChoice() const { return bHasPendingRequest; }

	UFUNCTION(BlueprintPure, Category = "Rune Choice")
	const FRuneChoiceRequest& GetPendingRequest() const { return PendingRequest; }

	/** 3지선다가 열렸다 (ARAPC가 위젯을 띄운다) */
	UPROPERTY(BlueprintAssignable, Category = "Rune Choice")
	FRuneChoiceRequestedSignature OnRuneChoiceRequested;

	/** 3지선다가 끝났다 (ARAPC가 위젯을 내리고, 성소가 사용 처리한다) */
	UPROPERTY(BlueprintAssignable, Category = "Rune Choice")
	FRuneChoiceResolvedSignature OnRuneChoiceResolved;

private:
	/** ChoiceStream을 현재 RunSeed로 맞춘다. */
	void EnsureChoiceStream();

	UPROPERTY(Transient)
	FRuneChoiceRequest PendingRequest;

	bool bHasPendingRequest = false;

	/** 지금 열린 요청에 쓴 풀의 bRememberSkippedChoices */
	bool bPendingRemembersSkipped = false;

	/** 건너뛴 요청의 후보 (Source → 후보). 같은 Source가 다시 열 때 쓰고 지운다. */
	TMap<TWeakObjectPtr<UObject>, TArray<TWeakObjectPtr<URuneDefinitionDA>>> SkippedChoices;

	FRandomStream ChoiceStream;

	/** ChoiceStream을 초기화한 RunSeed (다르면 다시 초기화) */
	int32 ChoiceStreamRunSeed = 0;

	bool bChoiceStreamInitialized = false;
};
