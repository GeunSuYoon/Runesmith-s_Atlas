#include "Data/EquipmentDS.h"

#include "Engine/DataTable.h"
#include "RA.h"

UEquipmentDS::UEquipmentDS()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Equipment");
}

bool UEquipmentDS::FindGrade(EEquipmentGrade Grade, FEquipmentGradeRow& OutRow)
{
	const FString GradeName = StaticEnum<EEquipmentGrade>()->GetNameStringByValue(static_cast<int64>(Grade));
	const UDataTable* Table = GetDefault<UEquipmentDS>()->GradeTable.LoadSynchronous();
	const FEquipmentGradeRow* Row = Table
		? Table->FindRow<FEquipmentGradeRow>(FName(*GradeName), TEXT("Equipment grade"), false)
		: nullptr;
	if (!Row)
	{
		OutRow = FEquipmentGradeRow();
		UE_LOG(LogRA, Warning, TEXT("[Equipment] Missing grade data for %s in %s. Using defaults."),
			*GradeName, *GetNameSafe(Table));
		return false;
	}

	OutRow = *Row;
	return true;
}
