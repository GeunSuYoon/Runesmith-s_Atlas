#include "Rune/RuneEffectAct.h"

#include "Data/RuneDefinitionDA.h"

// T010: 헤더 계약대로 구현한다.

ARuneEffectAct::ARuneEffectAct()
{
	PrimaryActorTick.bCanEverTick = false;
}

ARuneEffectAct* ARuneEffectAct::SpawnRuneEffect(UWorld* World, TSubclassOf<ARuneEffectAct> EffectClass, const FTransform& Transform, const FRuneEffectContext& Context)
{
	return nullptr;
}

void ARuneEffectAct::InitializeRuneEffect(const FRuneEffectContext& InContext)
{
	RuneContext = InContext;
}

float ARuneEffectAct::GetValueAtStack(const FScalableFloat& Value) const
{
	return 0.f;
}

void ARuneEffectAct::BeginPlay()
{
	Super::BeginPlay();
}

bool ARuneEffectAct::IsValidEffectTarget(const AActor* Candidate) const
{
	return false;
}

bool ARuneEffectAct::ApplyEffectToTarget(TSubclassOf<UGameplayEffect> Effect, AActor* Target, const TMap<FGameplayTag, float>& ExtraSetByCaller) const
{
	return false;
}
