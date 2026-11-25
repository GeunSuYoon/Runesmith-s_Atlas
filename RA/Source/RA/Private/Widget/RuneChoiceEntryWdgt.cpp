#include "Widget/RuneChoiceEntryWdgt.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/RuneDefinitionDA.h"

// T011: 헤더 계약대로 구현한다.

void URuneChoiceEntryWdgt::SetChoice(int32 InChoiceIndex, URuneDefinitionDA* Rune, int32 CurrentStack)
{
	ChoiceIndex = InChoiceIndex;
}

void URuneChoiceEntryWdgt::NativeConstruct()
{
	Super::NativeConstruct();
}

void URuneChoiceEntryWdgt::NativeDestruct()
{
	Super::NativeDestruct();
}

void URuneChoiceEntryWdgt::HandleSelectClicked()
{
}
