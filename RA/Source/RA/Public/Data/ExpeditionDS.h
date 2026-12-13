#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ExpeditionDS.generated.h"

class UUserWidget;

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

	/** 플레이어가 쓰러진 뒤 구출되어 거점으로 옮겨질 때까지의 시간(초, M2-6). 이 동안 쓰러짐 안내(ARAPC::DeathNoticeClass)가 뜬다 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Rescue", meta = (ClampMin = "0"))
	float RescueDelay = 3.f;

	/** 저장 슬롯 이름 (USaveSubsys, 슬롯 1개) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Save")
	FString SaveSlotName = TEXT("RA_Save");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Save", meta = (ClampMin = "0"))
	int32 SaveUserIndex = 0;

	/** 에디터(PIE)에서도 저장을 불러오고 쓴다. 끄면 PIE는 매번 새 게임으로 시작하고 저장하지 않는다(패키지·Standalone은 항상 저장) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Save")
	bool bUseSaveInEditor = false;

	/**
	 * 로딩 화면 위젯 (ULoadingScreenSubsys, 2026-12-13 사용자 결정): 거점 → 던전, 던전 층 이동, 던전 → 거점 때 화면을 덮고 입력을 잠근다.
	 * 비우면 로딩 화면 없이 바로 옮긴다.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loading")
	TSoftClassPtr<UUserWidget> LoadingScreenClass;

	/** 화면을 덮는 시간(초) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loading", meta = (ClampMin = "0"))
	float LoadingFadeInTime = 0.25f;

	/** 다 덮인 뒤 일을 하기 전 기다리는 프레임 수(덮인 화면이 실제로 그려지도록) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loading", meta = (ClampMin = "0"))
	int32 LoadingCoverFrames = 2;

	/** 일이 끝난 뒤(맵을 옮겼으면 새 맵이 열린 뒤) 덮은 채로 두는 최소 시간(초). 끝나면 입력을 풀고 걷는다 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loading", meta = (ClampMin = "0"))
	float LoadingMinDuration = 0.5f;

	/** 화면을 걷는 시간(초). 걷는 동안에는 입력이 이미 풀려 있다 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loading", meta = (ClampMin = "0"))
	float LoadingFadeOutTime = 0.3f;
};
