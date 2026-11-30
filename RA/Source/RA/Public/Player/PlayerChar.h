// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "PlayerChar.generated.h"

class UCameraComponent;
class USpringArmComponent;
class URuneCombatComp;
class UInventoryComp;
class UEquipmentComp;

/**
 *  A controllable top-down perspective character
 */
UCLASS(abstract)
class APlayerChar : public ACombatChar
{
	GENERATED_BODY()

private:

	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** 룬 스택과 최초 발동 처리. 시작 룬(파쇄 등)은 블루프린트 기본값의 BaseRunes에 넣는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URuneCombatComp> RuneCombatComp;

	/** 탐사 배낭 + 안전 주머니 (M2-5) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInventoryComp> InventoryComp;

	/** 들고 있는 무기·방어구 인스턴스와 소켓 수 (M2-2) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEquipmentComp> EquipmentComp;

public:

	/** Constructor */
	APlayerChar();

	/** Initialization */
	virtual void BeginPlay() override;

	/** Update */
	virtual void Tick(float DeltaSeconds) override;

	/** Returns the camera component **/
	UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent.Get(); }

	/** Returns the Camera Boom component **/
	USpringArmComponent* GetCameraBoom() const { return CameraBoom.Get(); }

	URuneCombatComp* GetRuneCombatComp() const { return RuneCombatComp.Get(); }
	UEquipmentComp* GetEquipmentComp() const { return EquipmentComp.Get(); }

	UInventoryComp* GetInventoryComp() const { return InventoryComp.Get(); }

	/**
	 * 타격감 카메라 줌. 카메라 붐 길이를 ZoomRatio만큼 InTime 동안 당겼다가 OutTime 동안 되돌린다(실제 시간, 히트 스톱 중에도 진행).
	 * 진행 중에 다시 부르면 원래 길이를 기준으로 처음부터 다시 한다. 수치는 무기 데이터(FWeaponComboStep::ImpactCameraZoom*)에서 온다.
	 */
	void PlayImpactZoom(float ZoomRatio, float InTime, float OutTime);

private:
	void UpdateImpactZoom();

	/** 줌을 시작하기 전 붐 길이 (진행 중일 때만 유효) */
	float ZoomBaseArmLength = 0.f;
	float ZoomRatio = 0.f;
	float ZoomInTime = 0.f;
	float ZoomOutTime = 0.f;
	/** 줌 시작 실제 시각(FPlatformTime::Seconds). 0보다 작으면 줌 없음 */
	double ZoomStartTime = -1.0;
};

