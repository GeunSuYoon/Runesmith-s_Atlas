#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ExpeditionDS.generated.h"

class UDungeonDefinitionDA;

/**
 * 출정·귀환·거점 설정. 프로젝트 설정 > Game > Expedition (Config/DefaultGame.ini의 [/Script/RA.ExpeditionDS]).
 * UExpeditionSubsys가 읽는다.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Expedition"))
class RA_API UExpeditionDS : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UExpeditionDS();

	/** 귀환하면 여는 거점 레벨 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Town")
	TSoftObjectPtr<UWorld> TownLevel;

	/** 거점 화면의 "새 지도로 출정" 목록에 나오는 던전 (위에서부터) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Town")
	TArray<TSoftObjectPtr<UDungeonDefinitionDA>> ExpeditionDungeons;

	/** 새 게임 시작 골드 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Town", meta = (ClampMin = "0"))
	int32 StartingGold = 0;

	/** 보관함에 둘 수 있는 지도 수. 가득 차면 보관하지 못하고 판매만 할 수 있다. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Town", meta = (ClampMin = "1"))
	int32 MaxStoredMaps = 5;
};
