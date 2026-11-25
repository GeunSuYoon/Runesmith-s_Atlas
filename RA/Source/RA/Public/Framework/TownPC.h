#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TownPC.generated.h"

class UTownScreenWdgt;

/**
 * 거점(대장간) 레벨의 컨트롤러. BeginPlay에서 TownScreenClass 위젯을 만들어 화면에 띄우고,
 * 마우스 커서를 보이게 한 뒤 입력 모드를 UI 전용(FInputModeUIOnly, 포커스 = 거점 화면)으로 둔다.
 * 거점에는 폰이 없다(GM_Town의 DefaultPawnClass = None).
 */
UCLASS(abstract)
class RA_API ATownPC : public APlayerController
{
	GENERATED_BODY()

public:
	ATownPC();

	UFUNCTION(BlueprintPure, Category = "Town")
	UTownScreenWdgt* GetTownScreen() const { return TownScreen; }

protected:
	virtual void BeginPlay() override;

	/** 거점 화면 위젯 (WBP_Town_Screen) */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	TSubclassOf<UTownScreenWdgt> TownScreenClass;

private:
	UPROPERTY()
	TObjectPtr<UTownScreenWdgt> TownScreen;
};
