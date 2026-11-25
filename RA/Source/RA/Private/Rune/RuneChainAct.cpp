#include "Rune/RuneChainAct.h"

// T010: 헤더 계약대로 구현한다.

ARuneChainAct::ARuneChainAct()
{
}

void ARuneChainAct::BeginPlay()
{
	Super::BeginPlay();
}

void ARuneChainAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ARuneChainAct::ChainNext()
{
}
