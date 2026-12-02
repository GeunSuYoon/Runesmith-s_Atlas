#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "ScalableFloat.h"
#include "Data/FeedbackData.h"
#include "RuneEffectAct.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
class URuneDefinitionDA;

/**
 * 룬 효과 액터를 놓을 때 넘기는 정보.
 * 최초 발동(URuneCombatComp::ApplyHookEffect)과 후속 효과(URuneFollowUpGA, 다른 효과 액터)가 채운다.
 */
USTRUCT(BlueprintType)
struct RA_API FRuneEffectContext
{
	GENERATED_BODY()

	/** 룬 주인의 ASC. 효과 액터가 적용하는 GE의 소스다. */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	TWeakObjectPtr<UAbilitySystemComponent> SourceASC;

	/** 발동한 룬 정의 (GE 컨텍스트의 소스 오브젝트) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	TWeakObjectPtr<URuneDefinitionDA> Rune;

	/** 발동 당시의 중첩 수 (1~3). 효과 액터의 ScalableFloat를 이 레벨로 읽는다. */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	int32 Stack = 1;

	/** 발동 대상 (훅 대상, 넉백당한 적, 죽은 적 등). 없을 수 있다. */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	TWeakObjectPtr<AActor> TargetActor;

	/** 발동 이벤트의 수치 (공격 훅의 피해 배율, 방어막 최고치 등) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	float EventMagnitude = 0.f;

	/** 이 효과가 적용하는 GE에 그대로 넘길 SetByCaller 수치 (이미 중첩 레벨·배율이 반영된 값) */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	TMap<FGameplayTag, float> SetByCallerMagnitudes;

	/**
	 * 연쇄 깊이. 최초 발동이 놓은 액터는 0이고, 효과 액터가 같은 종류의 효과를 다시 놓을 때 1씩 늘린다.
	 * 각 효과 액터는 자기 데이터의 최대 깊이를 넘으면 더 놓지 않는다(무한 재발동 방지, AGENTS.md 3장).
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Rune")
	int32 ChainDepth = 0;

	/** 이 연쇄에서 이미 효과를 받은 액터. 연쇄가 같은 대상을 다시 고르지 않게 한다. (약한 참조 배열이라 블루프린트에 노출하지 않는다) */
	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> AffectedActors;
};

/**
 * 룬 효과 액터 기반 (M2-1). 최초 발동이나 후속 효과가 만든 "효과 자신"이다.
 * 장판·충격파·넉백·연쇄 번개처럼 GE 하나로 표현할 수 없는 후속 처리(겹침, 충돌, 주기, 연쇄)는 이 액터가 자신의 상태와 이벤트로 한다.
 * 효과 액터는 룬 최초 발동 훅(Event.Rune.*)을 보내지 않는다.
 *
 * 공통 동작 계약
 * - SpawnRuneEffect: SpawnActorDeferred → InitializeRuneEffect(Context) → FinishSpawning. Owner = 주인 아바타, Instigator = 주인 Pawn.
 *   같은 SourceASC·같은 클래스의 살아 있는 액터 수가 MaxInstancesPerSource(0 = 제한 없음, 레벨 = 중첩)를 넘으면 가장 오래된 것을 지운다.
 * - InitializeRuneEffect: Context 저장. BeginPlay에서 OnRuneEffectStarted(BP 연출)를 부르고, 파생 클래스가 효과를 시작한다.
 * - LifeSpan: 0보다 크면 그 시간 뒤 스스로 사라진다(파생 클래스가 더 일찍 Destroy할 수 있다).
 * - IsValidEffectTarget: ASC가 있고, 주인 아바타가 아니고, State.Dead가 없고, TargetTagRequirements를 만족하는 액터.
 * - ApplyEffectToTarget: SourceASC로 스펙을 만들어(레벨 = Stack, 소스 오브젝트 = Rune, Context.SetByCallerMagnitudes + 추가 수치) 대상에 적용한다.
 * - 수치(반경, 지속시간, 거리, 개수 등)는 파생 클래스의 FScalableFloat UPROPERTY(EditDefaultsOnly)로 두고 GetValueAtStack으로 읽는다.
 *   중첩별 값은 CurveTable(CT_Rune_*) 행으로 넣는다.
 */
UCLASS(abstract)
class RA_API ARuneEffectAct : public AActor
{
	GENERATED_BODY()

public:
	ARuneEffectAct();

	/**
	 * 효과 액터를 놓는다. 클래스가 없거나 SourceASC가 없으면 nullptr.
	 * @param Transform 위치·방향 (FRuneHookEffect::SpawnAt 규칙대로 호출하는 쪽이 정한다)
	 */
	static ARuneEffectAct* SpawnRuneEffect(UWorld* World, TSubclassOf<ARuneEffectAct> EffectClass, const FTransform& Transform, const FRuneEffectContext& Context);

	/** SpawnRuneEffect가 FinishSpawning 전에 부른다. */
	virtual void InitializeRuneEffect(const FRuneEffectContext& InContext);

	UFUNCTION(BlueprintPure, Category = "Rune")
	const FRuneEffectContext& GetRuneContext() const { return RuneContext; }

	/** ScalableFloat를 이 효과의 중첩 수(레벨)로 읽는다. */
	float GetValueAtStack(const FScalableFloat& Value) const;

protected:
	virtual void BeginPlay() override;

	/** 효과 대상이 될 수 있는지 (계약은 클래스 주석) */
	virtual bool IsValidEffectTarget(const AActor* Candidate) const;

	/**
	 * GE를 대상에 적용한다. 성공하면 true.
	 * @param ExtraSetByCaller Context.SetByCallerMagnitudes 위에 덮어쓸 수치 (벽 충돌 피해 배율 등)
	 */
	bool ApplyEffectToTarget(TSubclassOf<UGameplayEffect> Effect, AActor* Target, const TMap<FGameplayTag, float>& ExtraSetByCaller) const;

	/** 효과가 시작될 때 (BP 연출: 나이아가라, 사운드) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnRuneEffectStarted();

	/** 대상 하나에 효과를 적용했을 때 (BP 연출) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rune")
	void OnRuneEffectApplied(AActor* Target);

	/** 효과가 시작될 때 피드백 (M3-2, 본문 T036). OnRuneEffectStarted와 같은 때, 위치·회전 = 액터. 충격파·폭발처럼 강한 효과에만 셰이크 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Feedback")
	FImpactFeedback StartFeedback;

	/** 대상 하나에 효과를 적용했을 때 피드백 (M3-2, 본문 T036). OnRuneEffectApplied와 같은 때, 위치 = 대상 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect|Feedback")
	FImpactFeedback ApplyFeedback;

	/** 효과 대상 태그 조건 (예: Team.Enemy 필요). 비우면 주인 외 ASC를 가진 모든 액터 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect")
	FGameplayTagRequirements TargetTagRequirements;

	/** 같은 주인·같은 클래스로 동시에 살아 있을 수 있는 수. 0이면 제한 없음. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect")
	FScalableFloat MaxInstancesPerSource;

	/** 0보다 크면 이 시간(초) 뒤 사라진다. 레벨 = 중첩 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Effect")
	FScalableFloat EffectLifeSpan;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rune Effect")
	FRuneEffectContext RuneContext;
};
