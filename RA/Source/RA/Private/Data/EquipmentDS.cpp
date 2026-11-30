#include "Data/EquipmentDS.h"

#include "Engine/DataTable.h"

UEquipmentDS::UEquipmentDS()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Equipment");
}

bool UEquipmentDS::FindGrade(EEquipmentGrade Grade, FEquipmentGradeRow& OutRow)
{
	// TODO(T023): 계약대로 구현
	OutRow = FEquipmentGradeRow();
	return false;
}
