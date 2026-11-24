// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "PlayerChar.generated.h"

class UCameraComponent;
class USpringArmComponent;
class URuneCombatComp;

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

};

