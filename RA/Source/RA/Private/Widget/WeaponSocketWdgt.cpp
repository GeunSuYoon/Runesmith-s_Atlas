#include "Widget/WeaponSocketWdgt.h"

#include "Widget/RuneSocketSlotWdgt.h"

void UWeaponSocketWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// TODO(T024): 계약대로 구독 후 Refresh
}

void UWeaponSocketWdgt::NativeDestruct()
{
	// TODO(T024): 구독 해제
	Super::NativeDestruct();
}

void UWeaponSocketWdgt::Refresh()
{
	// TODO(T024): 계약대로 구현
}

void UWeaponSocketWdgt::HandleChanged()
{
	Refresh();
}
