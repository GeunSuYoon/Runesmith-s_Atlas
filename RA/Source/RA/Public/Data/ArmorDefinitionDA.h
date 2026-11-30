#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Data/EquipmentData.h"
#include "ArmorDefinitionDA.generated.h"

class UGameplayEffect;
class UTexture2D;

/** 방어구 한 등급의 효과 (README 4.2). 수치는 GE 에셋 + CurveTable로 두고 여기서는 에셋만 연결한다 */
USTRUCT(BlueprintType)
struct RA_API FArmorGradeEffect
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	EEquipmentGrade Grade = EEquipmentGrade::Common;

	/** 착용 동안 주인에게 거는 GE (이동 속도·최대 체력·피해 감소 등). 레벨 = 인스턴스 등급 번호(일반 1 ~ 전설 5)라 CurveTable 열로 등급별 수치를 읽는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TArray<TSubclassOf<UGameplayEffect>> GrantedEffects;

	/** 착용 동안 주인 ASC에 붙이는 루스 태그 (판금 희귀 이상 = State.StaggerResist 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	FGameplayTagContainer GrantedTags;

	/** 탐사 배낭 추가 칸 (가죽 +2/+4) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor", meta = (ClampMin = "0"))
	int32 BackpackSlotBonus = 0;

	/** 안전 주머니 추가 칸 (가죽 전설 +1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor", meta = (ClampMin = "0"))
	int32 SafePouchSlotBonus = 0;

	/** 효과 설명 (거점 장착 화면) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor", meta = (MultiLine = "true"))
	FText Description;
};

/**
 * 방어구 계열 하나 = 에셋 하나 (M2-2, README 4.2). 에셋 타입 "Armor"(DefaultGame.ini PrimaryAssetTypesToScan).
 * 이름은 DA_Armor_<계열>(DA_Armor_Leather, DA_Armor_Plate). 등급은 인스턴스(FArmorInstance)가 가진다.
 * 코드에 방어구 이름이 없다. 새 계열은 이 에셋만 더한다.
 */
UCLASS(BlueprintType)
class RA_API UArmorDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 그 등급의 효과. 정확히 같은 등급이 없으면 그보다 낮은 등급 중 가장 높은 것, 그것도 없으면 nullptr */
	const FArmorGradeEffect* FindGradeEffect(EEquipmentGrade Grade) const;

	/** ArmorId로 정의를 찾는다(에셋 매니저 경로 → 동기 로드). 없으면 nullptr */
	static UArmorDefinitionDA* Resolve(const FPrimaryAssetId& ArmorId);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TArray<FArmorGradeEffect> GradeEffects;
};
