#pragma once

#include "CoreMinimal.h"
#include "GAS/Ability/ItemUseGA.h"
#include "ItemFlareGA.generated.h"

/**
 * 탐지 조명탄 (M2-5, README 4.3: 주변 시야를 넓히고 인접 방의 표식 위치를 지도에 표시). 본문 T020.
 * 일정이 밀리면 가장 먼저 줄이는 항목(Milestones "일정이 밀릴 때").
 * - CanActivateAbility: Super + 던전이 있는 월드일 때만.
 * - UseItem: 지금 칸(UDungeonSubsys::GetPlayerCell)에서 RevealRadius(맨해튼 거리) 안의 격자 안 칸을
 *   UDungeonSubsys::RevealCells로 지도에 드러낸다. LightClass가 있으면 폰에 붙여 스폰하고 LightDuration 뒤 지운다.
 *   LightClass가 없으면 폰에 점광원(LightIntensity·LightRadius·LightColor·LightOffset)을 붙이고 LightDuration 뒤 지운다(12-03).
 */
UCLASS(Abstract)
class RA_API UItemFlareGA : public UItemUseGA
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

protected:
	virtual void UseItem() override;

	/** 드러낼 범위(칸, 맨해튼 거리). 1 = 상하좌우 인접 칸 */
	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare", meta = (ClampMin = "0"))
	int32 RevealRadius = 1;

	/** 폰에 붙일 빛 액터(선택). 비우면 지도 표시만 */
	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare")
	TSubclassOf<AActor> LightClass;

	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare", meta = (ClampMin = "0"))
	float LightDuration = 20.f;

	/** LightClass가 비어 있으면 폰에 점광원을 직접 붙인다 (2026-12-03 사용자 결정: 조명탄 시야 = 빛) */
	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare", meta = (ClampMin = "0"))
	float LightIntensity = 8000.f;

	/** 점광원 반경 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare", meta = (ClampMin = "0"))
	float LightRadius = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare")
	FLinearColor LightColor = FLinearColor(1.f, 0.85f, 0.6f);

	/** 점광원 위치 (폰 기준) */
	UPROPERTY(EditDefaultsOnly, Category = "Item|Flare")
	FVector LightOffset = FVector(0.f, 0.f, 250.f);
};
