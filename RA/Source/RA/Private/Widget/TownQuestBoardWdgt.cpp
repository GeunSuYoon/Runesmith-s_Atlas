#include "Widget/TownQuestBoardWdgt.h"

#include "Widget/TownQuestEntryWdgt.h"

// 본문은 T034(Codex)가 채운다. 헤더의 동작 계약을 따른다.

void UTownQuestBoardWdgt::Refresh()
{
	// T034
}

void UTownQuestBoardWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// T034
}

void UTownQuestBoardWdgt::NativeDestruct()
{
	// T034
	Super::NativeDestruct();
}

void UTownQuestBoardWdgt::HandleTownStateChanged()
{
	Refresh();
}
