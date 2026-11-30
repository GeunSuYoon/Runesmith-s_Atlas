#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EquipmentData.generated.h"

/** 장비 등급 (README 4.1 표). 무기·방어구 공용. 등급별 수치는 FEquipmentGradeRow 테이블에 둔다 */
UENUM(BlueprintType)
enum class EEquipmentGrade : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic,
	Legendary,
};

/**
 * 등급 한 줄 (M2-2). 행 이름 = 등급 이름(Common, Uncommon, Rare, Epic, Legendary).
 * 테이블은 UEquipmentDS::GradeTable(DT_Equipment_Grade ← Content/RA/Data/Equipment/Grade.csv).
 */
USTRUCT(BlueprintType)
struct RA_API FEquipmentGradeRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FText DisplayName;

	/** 무기 룬 소켓 총수 (영구 + 임시) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0"))
	int32 MaxSockets = 2;

	/** 그중 거점에서 영구 룬을 끼울 수 있는 수. 나머지 소켓은 출정 중 임시 룬이 채운다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0"))
	int32 PermanentSlots = 1;

	/** 사망 시 소실 확률 0~1 (M2-6 정산이 쓴다) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0", ClampMax = "1"))
	float LossChance = 0.f;

	/** UI 등급 색 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FLinearColor Color = FLinearColor::White;
};

/**
 * 거점이 가진 무기 한 자루. 저장(URASG, M2-6)에 그대로 들어가도록 에셋 포인터 없이 ID만 둔다.
 * 무기 정의는 PrimaryAssetId "Weapon:DA_Weapon_<이름>", 룬은 "Rune:DA_Rune_<이름>".
 */
USTRUCT(BlueprintType)
struct RA_API FWeaponInstance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	FGuid Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (AllowedTypes = "Weapon"))
	FPrimaryAssetId Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	EEquipmentGrade Grade = EEquipmentGrade::Common;

	/**
	 * 영구 룬 소켓. 길이는 그 등급의 PermanentSlots까지(빈 칸 = 무효 ID). 무기를 잃으면 함께 잃는다(README 6.3).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> PermanentRunes;

	bool IsValid() const { return Weapon.IsValid(); }
};

/** 거점이 가진 방어구 한 벌 */
USTRUCT(BlueprintType)
struct RA_API FArmorInstance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	FGuid Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (AllowedTypes = "Armor"))
	FPrimaryAssetId Armor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	EEquipmentGrade Grade = EEquipmentGrade::Common;

	bool IsValid() const { return Armor.IsValid(); }
};
