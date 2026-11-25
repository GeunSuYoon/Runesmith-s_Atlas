#include "Rune/RuneFieldAct.h"

// T010: 헤더 계약대로 구현한다.

ARuneFieldAct::ARuneFieldAct()
{
}

void ARuneFieldAct::BeginPlay()
{
	Super::BeginPlay();
}

void ARuneFieldAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ARuneFieldAct::PulseField()
{
}
