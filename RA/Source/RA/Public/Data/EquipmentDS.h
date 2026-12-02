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
 * - bGrantTestEquipment(Shipping 제외 빌드에서만): 새 게임 때 위 시작 장비 뒤에 TestWeapons·TestArmors·TestRunes를 더 넣는다.
 *   제작(M2-3) 전에 거점 장착·영구 룬 교체를 시험하기 위한 것이다. 장착은 그대로 첫 시작 무기·방어구.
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

	/**
	 * 구출 사망으로 보유 무기가 0개가 되면 지급하는 무기 (M2-6, README 6.3 소프트락 방지: 일반 망치, 소실 확률 0%인 등급).
	 * Id는 지급할 때 새로 만든다. 영구 룬 칸은 비워 둔다(PermanentRunes를 비우면 빈 칸으로 지급).
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	FWeaponInstance RescueWeapon;

	/** 개발용: 새 게임에 아래 시험 장비·룬을 더 지급한다 (Shipping 빌드에서는 무시) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test")
	bool bGrantTestEquipment = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test", meta = (EditCondition = "bGrantTestEquipment"))
	TArray<FWeaponInstance> TestWeapons;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test", meta = (EditCondition = "bGrantTestEquipment"))
	TArray<FArmorInstance> TestArmors;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Test", meta = (EditCondition = "bGrantTestEquipment", AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> TestRunes;
};
