#include "Widget/TownEquipEntryWdgt.h"

void UTownEquipEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// TODO(T024): 버튼 구독
}

void UTownEquipEntryWdgt::NativeDestruct()
{
	// TODO(T024): 구독 해제
	Super::NativeDestruct();
}

void UTownEquipEntryWdgt::SetWeapon(const FWeaponInstance& InWeapon, bool bEquipped, bool bSelected)
{
	InstanceId = InWeapon.Id;
	bIsWeapon = true;
	// TODO(T024): 계약대로 구현
}

void UTownEquipEntryWdgt::SetArmor(const FArmorInstance& InArmor, bool bEquipped)
{
	InstanceId = InArmor.Id;
	bIsWeapon = false;
	// TODO(T024): 계약대로 구현
}

void UTownEquipEntryWdgt::HandleSelectClicked()
{
	OnEntrySelected.Broadcast(InstanceId);
}

void UTownEquipEntryWdgt::HandleEquipClicked()
{
	// TODO(T024): EquipWeapon / EquipArmor
}
