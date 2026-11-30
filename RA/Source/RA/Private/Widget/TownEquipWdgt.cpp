#include "Widget/TownEquipWdgt.h"

#include "Widget/RuneSocketSlotWdgt.h"
#include "Widget/TownEquipEntryWdgt.h"

void UTownEquipWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// TODO(T024): 계약대로 구독 후 Refresh
}

void UTownEquipWdgt::NativeDestruct()
{
	// TODO(T024): 구독 해제
	Super::NativeDestruct();
}

void UTownEquipWdgt::Refresh()
{
	// TODO(T024): 계약대로 구현
}

void UTownEquipWdgt::HandleTownStateChanged()
{
	Refresh();
}

void UTownEquipWdgt::HandleWeaponSelected(FGuid WeaponId)
{
	SelectedWeaponId = WeaponId;
	SelectedSocketIndex = INDEX_NONE;
	Refresh();
}

void UTownEquipWdgt::HandleSocketClicked(int32 SlotIndex)
{
	// TODO(T024)
}

void UTownEquipWdgt::HandleOwnedRuneClicked(int32 RuneIndex)
{
	// TODO(T024)
}
