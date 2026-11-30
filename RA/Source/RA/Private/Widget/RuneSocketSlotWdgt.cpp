#include "Widget/RuneSocketSlotWdgt.h"

void URuneSocketSlotWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// TODO(T024): SlotButton OnClicked → HandleClicked
}

void URuneSocketSlotWdgt::NativeDestruct()
{
	// TODO(T024): 구독 해제
	Super::NativeDestruct();
}

void URuneSocketSlotWdgt::SetSocket(int32 InIndex, ERuneSocketState InState, URuneDefinitionDA* Rune)
{
	Index = InIndex;
	State = InState;
	// TODO(T024): 계약대로 구현
}

void URuneSocketSlotWdgt::SetClickable(bool bClickable)
{
	// TODO(T024)
}

void URuneSocketSlotWdgt::SetSelected(bool bSelected)
{
	// TODO(T024)
}

void URuneSocketSlotWdgt::HandleClicked()
{
	OnSocketClicked.Broadcast(Index);
}
