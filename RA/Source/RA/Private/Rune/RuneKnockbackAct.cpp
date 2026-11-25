#include "Rune/RuneKnockbackAct.h"

#include "GameFramework/Character.h"

// T010: 헤더 계약대로 구현한다.

ARuneKnockbackAct::ARuneKnockbackAct()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ARuneKnockbackAct::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void ARuneKnockbackAct::BeginPlay()
{
	Super::BeginPlay();
}

void ARuneKnockbackAct::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ARuneKnockbackAct::HandleBlocked(const FHitResult& Hit)
{
}

void ARuneKnockbackAct::FinishKnockback()
{
}
