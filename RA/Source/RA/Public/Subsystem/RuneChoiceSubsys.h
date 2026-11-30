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

	/** 이번 출정에 남은 전체 리롤 횟수 (요청·리롤 때 채운다) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	int32 RerollsRemaining = 0;

	/** 이번 출정의 최대 리롤 횟수 (던전 정의 RuneChoiceRerolls) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune Choice")
	int32 RerollsMax = 0;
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
 * - 건너뛰기는 없다(2026-11-26, 사용자 결정). 3지선다가 열리면 반드시 하나를 고른다.
 * - RerollRuneChoice: 전체 리롤. 남은 횟수가 있으면 지금 보이는 후보를 빼고 같은 풀로 새로 뽑아 PendingRequest.Choices를 바꾸고
 *   사용 횟수를 1 늘린 뒤 true(호출한 위젯이 GetPendingRequest로 다시 그린다). 남은 횟수가 없거나 뺄 후보 말고 뽑을 룬이 없으면
 *   아무것도 바꾸지 않고 false. 횟수는 이 월드(= 한 출정) 동안 유지되고, 최대치는 현재 던전 정의의 RuneChoiceRerolls(없으면 0).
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

	/** 후보 하나를 고른다. 임시 소켓이 다 찼으면(IsTempSocketFull) 아무것도 바꾸지 않고 false → UI가 교체를 묻는다(M2-2). */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool ConfirmRuneChoice(int32 ChoiceIndex);

	/** 후보 하나를 골라 임시 룬 ReplaceIndex 자리에 넣는다(소켓이 다 찼을 때, 2026-11-30 사용자 결정). 영구 룬은 바꿀 수 없다. */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool ConfirmRuneChoiceReplacing(int32 ChoiceIndex, int32 ReplaceIndex);

	/**
	 * 고르지 않고 닫는다. 임시 소켓이 다 찼을 때만 허용한다(그 밖에는 반드시 고른다). OnRuneChoiceResolved(Source, nullptr)를
	 * 보내므로 성소는 사용 처리되지 않고 남는다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool CancelRuneChoice();

	/** 진행 중인 요청의 고르는 폰이 임시 소켓을 다 채웠는지 */
	UFUNCTION(BlueprintPure, Category = "Rune Choice")
	bool IsTempSocketFull() const;

	/** 지금 보이는 후보를 빼고 새로 뽑는다 (전체 리롤). 계약은 클래스 주석 */
	UFUNCTION(BlueprintCallable, Category = "Rune Choice")
	bool RerollRuneChoice();

	/** 이번 출정에 남은 전체 리롤 횟수 */
	UFUNCTION(BlueprintPure, Category = "Rune Choice")
	int32 GetRerollsRemaining() const;

	/** 이번 출정의 최대 리롤 횟수 (현재 던전 정의의 RuneChoiceRerolls, 없으면 0) */
	UFUNCTION(BlueprintPure, Category = "Rune Choice")
	int32 GetRerollsMax() const;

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

	/** 지금 열린 요청을 뽑은 풀 (리롤에 쓴다) */
	UPROPERTY(Transient)
	TObjectPtr<const URuneChoicePoolDA> PendingPool;

	/** 이 월드(한 출정)에서 쓴 리롤 횟수 */
	int32 RerollsUsed = 0;

	FRandomStream ChoiceStream;

	/** ChoiceStream을 초기화한 RunSeed (다르면 다시 초기화) */
	int32 ChoiceStreamRunSeed = 0;

	bool bChoiceStreamInitialized = false;
};
