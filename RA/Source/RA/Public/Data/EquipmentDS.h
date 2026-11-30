#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Data/EquipmentData.h"
#include "EquipmentDS.generated.h"

class UDataTable;

/**
 * 장비·소켓 설정 (M2-2). 프로젝트 설정 > Game > Equipment (Config/DefaultGame.ini의 [/Script/RA.EquipmentDS]).
 *
 * 동작 계약
 * - FindGrade(등급, Out): GradeTable을 동기 로드해 행 이름 = UEnum 이름(StaticEnum<EEquipmentGrade>()->GetNameStringByValue)으로 찾는다.
 *   테이블·행이 없으면 false(Out은 기본값: 소켓 2, 영구 1, 소실 0).
 * - 새 게임(UExpeditionSubsys가 FTownState를 처음 초기화할 때) StartingWeapons·StartingArmors·StartingRunes를 거점 자산에 넣고
 *   첫 무기를 장착한다. Id가 무효인 인스턴스는 그때 새 Guid를 준다.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Equipment"))
class RA_API UEquipmentDS : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UEquipmentDS();

	static bool FindGrade(EEquipmentGrade Grade, FEquipmentGradeRow& OutRow);

	/** 등급 테이블 (행 구조 FEquipmentGradeRow) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.EquipmentGradeRow"))
	TSoftObjectPtr<UDataTable> GradeTable;

	/** 새 게임 지급 무기 (README 5장: 파쇄 룬이 낀 일반 망치) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Start")
	TArray<FWeaponInstance> StartingWeapons;

	/** 새 게임 지급 방어구 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Start")
	TArray<FArmorInstance> StartingArmors;

	/** 새 게임 보유 영구 룬 (무기에 끼지 않은 것) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Start", meta = (AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> StartingRunes;
};
