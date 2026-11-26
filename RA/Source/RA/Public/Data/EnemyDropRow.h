#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UObject/PrimaryAssetId.h"
#include "EnemyDropRow.generated.h"

/**
 * 적 부산물 드롭 한 줄 (M2-4). 적 BP의 AEnemyChar::DropTable(DT_Enemy_<이름>_Drop)에 넣는다.
 * 원본 CSV는 Content/RA/Data/Enemy/<이름>Drop.csv (GenerateRules 1.3, 던전에 묶이지 않는 데이터).
 * ItemId는 아이템 정의의 PrimaryAssetId("Item:<에셋 이름>")다. 아이템 정의 에셋은 M2-5에서 만든다. 그 전에는 이름표로만 쓴다.
 */
USTRUCT(BlueprintType)
struct RA_API FEnemyDropRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 떨어뜨릴 아이템 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	FPrimaryAssetId ItemId;

	/** 이 줄이 떨어질 확률 (0~1) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "1"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "1"))
	int32 MaxCount = 1;
};
