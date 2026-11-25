#include "Widget/TownStoredMapEntryWdgt.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Subsystem/ExpeditionSubsys.h"

void UTownStoredMapEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	// TODO(T006): 버튼 연결
}

void UTownStoredMapEntryWdgt::SetStoredMap(const FStoredMap& Map, const FMapValuation& Value, bool bCanDepart)
{
	// TODO(T006)
}

UExpeditionSubsys* UTownStoredMapEntryWdgt::GetExpeditionSubsys() const
{
	// TODO(T006)
	return nullptr;
}

void UTownStoredMapEntryWdgt::HandleDepartClicked()
{
	// TODO(T006)
}

void UTownStoredMapEntryWdgt::HandleSellClicked()
{
	// TODO(T006)
}
