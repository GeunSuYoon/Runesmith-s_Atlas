#include "Widget/QuestTrackerWdgt.h"

// 본문은 T034(Codex)가 채운다. 헤더의 동작 계약을 따른다.

void UQuestTrackerWdgt::Refresh()
{
	// T034
}

void UQuestTrackerWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// T034
}

void UQuestTrackerWdgt::NativeDestruct()
{
	// T034
	Super::NativeDestruct();
}

void UQuestTrackerWdgt::HandleDungeonChanged()
{
	Refresh();
}

void UQuestTrackerWdgt::HandleFloorChanged(int32 FloorIndex)
{
	Refresh();
}

void UQuestTrackerWdgt::HandleMarkSurveyed(FIntPoint Coord, FName MarkRowName)
{
	Refresh();
}

void UQuestTrackerWdgt::HandleEnemyKilled(AEnemyChar* Enemy)
{
	Refresh();
}
