#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Data/ExpeditionData.h"
#include "RASG.generated.h"

/**
 * 저장 파일 하나 (M2-6, README 8.1 "저장"). 슬롯은 하나(UExpeditionDS::SaveSlotName).
 * 거점 자산 FTownState를 그대로 담는다(골드·재료·부산물·보관 지도와 MapSeed·보유 장비·해금 제작식/룬·룬 해금률·상점 누적 지출·준비물).
 * 모두 ID·값 기반이라 에셋 포인터가 없다. 완료 의뢰 ID는 M3-1에서 FTownState에 더하면 같이 저장된다.
 * 진행 중인 출정은 저장하지 않는다: 탐사 중 강제 종료하면 출발 직전 상태로 재개한다(README 7.3).
 */
UCLASS()
class RA_API URASG : public USaveGame
{
	GENERATED_BODY()

public:
	/** 저장 형식 번호. 형식을 바꾸면 CurrentVersion을 올리고 USaveSubsys에서 옛 형식을 고친다 */
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY()
	int32 SaveVersion = CurrentVersion;

	UPROPERTY()
	FTownState TownState;

	/** 귀환 뒤 판매/보관을 고르지 않은 지도. 거점에서 종료해도 남는다 */
	UPROPERTY()
	FExpeditionResult PendingResult;
};
