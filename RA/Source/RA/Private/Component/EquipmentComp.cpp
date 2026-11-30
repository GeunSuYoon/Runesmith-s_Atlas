#include "Component/EquipmentComp.h"

UEquipmentComp::UEquipmentComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEquipmentComp::BeginPlay()
{
	Super::BeginPlay();
	// TODO(T023): 계약대로 구현
}

void UEquipmentComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// TODO(T023): RemoveArmorEffects
	Super::EndPlay(EndPlayReason);
}

void UEquipmentComp::ApplyLoadout(const FWeaponInstance& InWeapon, const FArmorInstance& InArmor)
{
	// TODO(T023): 계약대로 구현
}

int32 UEquipmentComp::GetMaxSockets() const
{
	// TODO(T023)
	return -1;
}

void UEquipmentComp::RemoveArmorEffects()
{
	// TODO(T023)
}
