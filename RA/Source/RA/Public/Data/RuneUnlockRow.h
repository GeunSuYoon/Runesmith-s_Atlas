#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "RuneUnlockRow.generated.h"

/**
 * 룬 제작법 해금률 한 줄 (M2-6, README 5장 "룬별 해금률 증가량은 데이터로 관리").
 * 행 이름 = 룬 에셋 이름(룬 ID의 PrimaryAssetName, 예: DA_Rune_<이름>). 새 룬은 행만 추가한다.
 * 테이블 = UTownDS::RuneUnlockTable (DT_Rune_Unlock ← Content/RA/Data/Rune/Unlock.csv).
 */
USTRUCT(BlueprintType)
struct RA_API FRuneUnlockRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 무사 귀환 때 임시 소켓에 이 룬이 하나 끼어 있으면 더하는 해금률 (0~1, 1 = 한 번에 해금). 0이면 귀환으로 해금되지 않는다(의뢰 보상 전용) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune", meta = (ClampMin = "0", ClampMax = "1"))
	float ProgressPerReturn = 0.f;
};
