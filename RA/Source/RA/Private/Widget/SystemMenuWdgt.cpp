#include "Widget/SystemMenuWdgt.h"

// 본문: T037 (Codex)

void USystemMenuWdgt::RequestClose()
{
	OnCloseRequested.Broadcast(this);
}

void USystemMenuWdgt::Refresh()
{
}

void USystemMenuWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void USystemMenuWdgt::HandleResumeClicked()
{
}

void USystemMenuWdgt::HandleOptionsClicked()
{
}

void USystemMenuWdgt::HandleQuitClicked()
{
}

void USystemMenuWdgt::HandleQuitConfirmClicked()
{
}

void USystemMenuWdgt::HandleQuitCancelClicked()
{
}

void USystemMenuWdgt::HandleSkipTutorialClicked()
{
}

void USystemMenuWdgt::HandleCameraShakeChanged(bool bIsChecked)
{
}
