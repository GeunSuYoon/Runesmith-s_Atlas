#include "Framework/TownPC.h"

#include "Subsystem/ExpeditionSubsys.h"
#include "Widget/TownScreenWdgt.h"

ATownPC::ATownPC()
{
	bShowMouseCursor = true;
}

void ATownPC::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}
	if (!TownScreenClass)
	{
		UE_LOG(LogExpedition, Warning, TEXT("'%s': TownScreenClass가 없습니다."), *GetName());
		return;
	}

	TownScreen = CreateWidget<UTownScreenWdgt>(this, TownScreenClass);
	if (!TownScreen)
	{
		return;
	}

	TownScreen->SetIsFocusable(true);
	TownScreen->AddToViewport();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(TownScreen->TakeWidget());
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}
