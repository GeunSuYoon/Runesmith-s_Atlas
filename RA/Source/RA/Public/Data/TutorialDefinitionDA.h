#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Data/InventoryData.h"
#include "TutorialDefinitionDA.generated.h"

/** 튜토리얼 한 단계 (M3-2) */
USTRUCT(BlueprintType)
struct FTutorialStep
{
	GENERATED_BODY()

	/** 단계 제목 (예: "이동") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial")
	FText Title;

	/** 안내 문구 (예: "WASD로 움직이세요") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial", meta = (MultiLine = true))
	FText Description;

	/**
	 * 이 태그 이벤트가 RequiredCount번 오면 단계를 끝낸다.
	 * Tutorial.* = ARAPC 입력(NotifyTutorialEvent), 그 밖의 태그 = 플레이어 ASC GameplayEvent(예: Event.Rune.BasicHit, Event.Rune.ComboFinisherHit).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial")
	FGameplayTag CompleteEvent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial", meta = (ClampMin = "1"))
	int32 RequiredCount = 1;

	/** 단계를 시작할 때 플레이어에게 넣을 아이템 (퀵슬롯 연습용 물약 등). 소모품은 빈 퀵슬롯부터(UInventoryComp::AddItemToQuickSlot) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial")
	TArray<FItemStack> GrantItems;
};

/**
 * 훈련장 튜토리얼 정의 (M3-2, 사용자 결정 12-02: 새 게임이면 거점 훈련장에서 단계 과제형 튜토리얼, 건너뛰기 가능).
 * 단계·문구·순서는 이 에셋에서 바꾼다. 훈련장 볼륨(ATrainingZoneVol::TutorialDefinition)이 가리킨다.
 */
UCLASS(BlueprintType)
class RA_API UTutorialDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial")
	TArray<FTutorialStep> Steps;

	/** 모든 단계를 끝냈을 때 잠깐 보일 문구 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tutorial", meta = (MultiLine = true))
	FText CompletedMessage;
};
