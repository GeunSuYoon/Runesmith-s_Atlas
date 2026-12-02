#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameOptionSubsys.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameOptionsChanged);

/**
 * 플레이어 옵션 (M3-2, 사용자 결정 12-02: Esc 시스템 메뉴의 설정, 지금은 카메라 셰이크만).
 * 게임 저장(URASG)과 따로 사용자 설정 파일(Saved/Config/<플랫폼>/GameUserSettings.ini, [/Script/RA.GameOptionSubsys])에 남는다.
 * 저장 슬롯을 지워도(RA.SaveDelete) 옵션은 남는다. 항목을 더할 때는 Config 프로퍼티 + 게터/세터를 같은 방식으로 더한다.
 *
 * 동작 계약
 * - Initialize: LoadConfig()로 파일 값을 읽는다.
 * - Set*: 값이 바뀌면 SaveConfig() 후 OnGameOptionsChanged.
 */
UCLASS(config = GameUserSettings)
class RA_API UGameOptionSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Options")
	bool IsCameraShakeEnabled() const { return bCameraShakeEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Options")
	void SetCameraShakeEnabled(bool bEnabled);

	/** 모든 셰이크 세기에 곱하는 배율 (지금은 메뉴에 없다, ini에서만) */
	UFUNCTION(BlueprintPure, Category = "Options")
	float GetCameraShakeScale() const { return CameraShakeScale; }

	UFUNCTION(BlueprintCallable, Category = "Options")
	void SetCameraShakeScale(float NewScale);

	UPROPERTY(BlueprintAssignable, Category = "Options")
	FOnGameOptionsChanged OnGameOptionsChanged;

	/** 월드 컨텍스트에서 찾는다(없으면 nullptr) */
	static UGameOptionSubsys* Get(const UObject* WorldContext);

protected:
	UPROPERTY(Config)
	bool bCameraShakeEnabled = true;

	UPROPERTY(Config)
	float CameraShakeScale = 1.f;
};
