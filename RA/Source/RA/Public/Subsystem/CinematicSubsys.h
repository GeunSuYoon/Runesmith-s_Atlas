#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/CinematicData.h"
#include "CinematicSubsys.generated.h"

class AEnemyChar;
class ACombatChar;
class ALevelSequenceActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCinematicStateChanged, bool, bPlaying);

/**
 * 전투 중 연출 (M3-2, 사용자 결정 12-02: 전투 정지 + 컷 카메라, 보스가 방 가운데로 뛰어 옮긴 뒤 포효).
 *
 * 동작 계약
 * - PlayEnemyCinematic(적, 연출): 이미 재생 중이거나 적이 죽었으면 false.
 *   1) 정지: 월드의 살아 있는 ACombatChar 모두에 State.Cinematic·State.Invincible 루스 태그를 붙인다(적은 ActionBlockedTags로 멈추고,
 *      피해는 무적으로 0). 플레이어 폰은 Ability.Combo·Ability.Dodge 어빌리티를 취소하고 이동을 멈춘다. OnCinematicStateChanged(true)
 *      → ARAPC가 지도·팝업을 닫고 HUD를 숨기고 입력을 무시한다.
 *   2) 도약(bLeapToCellCenter): 적의 지금 칸 가운데(UDungeonSubsys::CellToWorld, 높이는 적의 지금 높이)로 LeapDuration 동안 포물선 이동.
 *      도착점 근처에 플레이어가 있으면 플레이어를 바깥으로 밀어 겹치지 않게 한다. 적은 플레이어를 바라본다. 착지 때 LandFeedback.
 *   3) 포효: RoarAnimation 재생, RoarFeedbackDelay 뒤 RoarFeedback. 동시에 Sequence가 있으면 스폰해 TransformOrigin = (칸 가운데, 적 방향),
 *      ActorBindingTag = 적, PlayerBindingTag = 플레이어로 묶고 재생(끝나면 상태 복원). 없으면 HoldDuration 동안 기다린다.
 *   4) 끝: 태그를 떼고 시퀀스 액터를 지우고 OnCinematicStateChanged(false).
 * - 적이 연출 중 사라지면 바로 끝낸다. 월드가 정리될 때도 끝낸다.
 * - 체력 비율 감시는 AEnemyChar가 한다(HealthCinematics).
 */
UCLASS()
class RA_API UCinematicSubsys : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	bool PlayEnemyCinematic(AEnemyChar* Enemy, const FEnemyHealthCinematic& Cinematic);

	UFUNCTION(BlueprintPure, Category = "Cinematic")
	bool IsCinematicPlaying() const { return Phase != EPhase::None; }

	/** 재생 중인 연출을 바로 끝낸다 */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void StopCinematic();

	UPROPERTY(BlueprintAssignable, Category = "Cinematic")
	FOnCinematicStateChanged OnCinematicStateChanged;

	static UCinematicSubsys* Get(const UObject* WorldContext);

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	enum class EPhase : uint8 { None, Leap, Roar };

	void BeginFreeze();
	void EndFreeze();
	void StartRoar();
	void PushPlayerAway(const FVector& Center, float Radius);

	UFUNCTION()
	void HandleSequenceFinished();

	EPhase Phase = EPhase::None;
	FEnemyHealthCinematic Current;
	TWeakObjectPtr<AEnemyChar> Enemy;
	TArray<TWeakObjectPtr<ACombatChar>> FrozenChars;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	FVector LeapStart = FVector::ZeroVector;
	FVector LeapEnd = FVector::ZeroVector;
	float PhaseTime = 0.f;
	bool bRoarFeedbackPlayed = false;
	bool bSequencePlaying = false;
	bool bHadSequence = false;
};
