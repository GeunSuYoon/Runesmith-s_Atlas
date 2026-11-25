#include "Widget/TownDepartEntryWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

void UTownDepartEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// TODO(T006): 버튼 연결
}

void UTownDepartEntryWdgt::SetDungeon(const TSoftObjectPtr<UDungeonDefinitionDA>& InDungeon)
{
	// TODO(T006)
}

void UTownDepartEntryWdgt::SetCanDepart(bool bCanDepart)
{
	// TODO(T006)
}

void UTownDepartEntryWdgt::HandleDepartClicked()
{
	// TODO(T006)
}
