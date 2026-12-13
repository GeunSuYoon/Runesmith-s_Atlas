#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Data/CinematicData.h"
#include "Data/FeedbackData.h"
#include "Data/EnemyAnimSet.h"
#include "Interface/PoolableIntf.h"
#include "EnemyChar.generated.h"

class UBehaviorTree;
class UDataTable;
class ALootDropAct;
class UCombatHealthBarWdgt;
class UWidgetComponent;
class UStaticMeshComponent;
struct FEnemyDataRow;

/**
 * 적 공용 기반 (M2-4, 본문 T015). 적 한 종 = 이 클래스를 상속한 블루프린트(BP_Enemy<이름>Char) 하나.
 * 능력치(InitStatsTable)·공격 어빌리티(StartupAbilities = UEnemyAttackGA 계열 BP)·피격 반응(HitReactComp)·
 * AI(BehaviorTree + AI 수치)·드롭(DropTable)을 모두 BP 기본값과 데이터로 정한다. 코드에서 특정 적 이름을 참조하지 않는다.
 * AIControllerClass 기본값 = AEnemyAIC, AutoPossessAI = PlacedInWorldOrSpawned. DefaultOwnedTags에 Team.Enemy를 넣는다(BP).
 *
 * 동작 계약
 * - BeginPlay: UEnemyEncounterSubsys::RegisterEnemy(this). 주인 ASC에 ActionBlockedTags 각 태그의
 *   RegisterGameplayTagEvent(NewOrRemoved)를 걸어, 하나라도 붙으면 OnActionBlocked: Ability.EnemyAttack 어빌리티 취소 +
 *   AI 이동 정지(AAIController::StopMovement). 행동 재개는 BT(UEnemyTargetBTS의 CanAct 키)가 한다.
 * - CanAct(): 살아 있고 ActionBlockedTags 중 하나도 없으면 true. BT 서비스·공격 GA가 쓴다.
 * - CombatTarget: UEnemyTargetBTS가 정하는 현재 목표(플레이어 폰). 공격 GA가 방향을 잡는 데 쓴다.
 * - HandleDeath (ACombatChar가 체력 0일 때 한 번 부른다):
 *   1) Super::HandleDeath → 모든 어빌리티 취소, AI 정지(BrainComponent StopLogic, StopMovement), 이동 끄기(DisableMovement),
 *      캡슐 충돌을 Pawn·Visibility에 무시로 바꾼다(플레이어 길을 막지 않게).
 *   2) OnEnemyDied(BP 연출).
 *   3) 처치 훅: Killer = GetLastDamageInstigator(). Killer에 ASC가 있고 같은 진영이 아니면
 *      Event.Rune.EnemyKill을 Killer에게 보낸다(Instigator = Killer, Target = 이 적, EventMagnitude = 0). 룬 훅 Payload 규칙 그대로.
 *   4) 드롭: SpawnDrops() — DropTable(FEnemyDropRow) 각 행을 Chance로 판정, Count = [MinCount, MaxCount],
 *      DropActorClass(비면 ALootDropAct)를 발밑에서 DropScatterRadius 안에 스폰해 InitializeDrop(ItemId, Count).
 *      난수는 FMath(부산물 개수는 지도·시드와 무관).
 *   5) UEnemyEncounterSubsys::NotifyEnemyDied(this, Killer).
 *   6) DeathLifeSpan > 0이면 SetLifeSpan(DeathLifeSpan).
 *   (M3-2, 본문 T036) 1) 직후 UFeedbackSubsys::Play(DeathFeedback, 액터 위치, 액터 회전).
 * - 체력 비율 연출 (M3-2, Claude 구현): BeginPlay에서 Health 속성 변경을 구독한다. 살아 있고 체력/최대 체력이 HealthCinematics[i].HealthRatio
 *   이하로 처음 내려가면 그 항목을 재생 완료로 표시하고 UCinematicSubsys::PlayEnemyCinematic(this, 항목). 한 번에 여러 개가 걸리면 앞의 것만 재생한다.
 *   State.Cinematic은 ActionBlockedTags에 늘 들어간다(BP 값과 무관, BeginPlay에서 더함).
 * - EndPlay: 죽지 않고 사라지면(층 이동으로 지워짐) UEnemyEncounterSubsys::UnregisterEnemy(this) — 정리로 치지 않는다.
 */
UCLASS(abstract)
class RA_API AEnemyChar : public ACombatChar, public IPoolableIntf
{
	GENERATED_BODY()

public:
	AEnemyChar();

	/** 행동할 수 있는지 (살아 있고 ActionBlockedTags 없음) */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool CanAct() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	AActor* GetCombatTarget() const { return CombatTarget.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void SetCombatTarget(AActor* NewTarget) { CombatTarget = NewTarget; }

	UBehaviorTree* GetBehaviorTree() const { return BehaviorTree; }
	float GetDetectRadius() const { return DetectRadius; }
	float GetLoseTargetRadius() const { return LoseTargetRadius; }
	float GetAttackRange() const { return AttackRange; }
	bool RequiresLineOfSight() const { return bRequireLineOfSight; }

	/**
	 * 거리 조절 수치 (BT 노드가 읽는다). 모두 이 적의 BP 값 × 현재 던전 정의의 EnemyPositioningScale(던전 없으면 1)이다.
	 * - RetreatDistance: 목표가 이보다 가까우면 UEnemyTargetBTS가 TooClose 키를 켠다(0이면 물러나지 않음).
	 * - KeepDistance: UEnemyRepositionBTT(KeepDistance)가 물러날 거리.
	 * - OrbitDistance·OrbitAngleStep: UEnemyRepositionBTT(Orbit)의 둘레 반경과 한 번에 도는 각도(각도는 배율 없음).
	 */
	float GetRetreatDistance() const { return RetreatDistance * GetPositioningScale(); }
	float GetKeepDistance() const { return KeepDistance * GetPositioningScale(); }
	float GetOrbitDistance() const { return OrbitDistance * GetPositioningScale(); }
	float GetOrbitAngleStep() const { return OrbitAngleStep; }

	/** 현재 던전 정의의 EnemyPositioningScale (던전이 없으면 1) */
	float GetPositioningScale() const;

	/** EnemyData가 가리키는 행. 비었거나 행이 없으면 nullptr(BP 기본값을 그대로 쓴다) */
	const FEnemyDataRow* GetEnemyData() const;

	/** 기본 애니메이션 묶음 (UEnemyAnimInst가 읽는다) */
	const FEnemyAnimSet& GetAnimSet() const { return AnimSet; }

	/** 보스인지 (M3-1). 보스 체력 바(UBossHealthBarWdgt)와 UEnemyEncounterSubsys::OnBossChanged가 쓴다 */
	UFUNCTION(BlueprintPure, Category = "Enemy|Boss")
	bool IsBoss() const { return bIsBoss; }

	/** 보스 체력 바·의뢰 조건에 보일 이름. DisplayName이 비면 클래스 이름 */
	UFUNCTION(BlueprintPure, Category = "Enemy|Boss")
	FText GetEnemyDisplayName() const;

	/** 죽을 때 DropTable 부산물을 떨어뜨릴지 (기본 true). 소환된 적(UEnemySummonGA)은 스폰 전에 끈다(M3-1) */
	void SetDropsEnabled(bool bEnabled) { bDropsEnabled = bEnabled; }

	/** 이 적이 죽을 때 함께 죽을 적을 더한다 (보스가 소환한 적, 2026-12-02 사용자 결정) */
	void AddLinkedMinion(AEnemyChar* Minion) { if (Minion) { LinkedMinions.Add(Minion); } }

	/**
	 * 주인과 함께 죽는다: 체력을 0으로 만들어 평소 사망 흐름(HandleDeath)을 탄다. 다만 처치 훅(Event.Rune.EnemyKill)과 부산물은 내지 않는다.
	 * 처치 수(UEnemyEncounterSubsys)와 칸 정리는 평소처럼 센다.
	 */
	void DieWithOwner();

	/**
	 * 오브젝트 풀 (2026-12-13 사용자 결정). 꺼낼 때: 능력치·태그·GE·피격 반응·AI·이동·체력 바·연출 기록을 BeginPlay 직후 상태로 되돌리고
	 * 칸 적 무리에 다시 등록한다. 넣을 때: 등록을 풀고 어빌리티·AI·이동을 멈춘다. 죽으면 DeathLifeSpan 뒤 지우는 대신 풀에 넣는다.
	 */
	virtual void OnPoolAcquired_Implementation() override;
	virtual void OnPoolReleased_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void HandleDeath() override;

	/** 사망 연출용 블루프린트 이벤트. HandleDeath에서 한 번 호출된다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnEnemyDied();

	/**
	 * 이 적의 수치 행(FEnemyDataRow, 2026-11-26 사용자 결정). 지정하면 BeginPlay에서 능력치(MaxHealth·AttackPower·DamageReduction·MoveSpeed,
	 * Health = MaxHealth)·AI 거리·피격 반응을 이 행으로 덮어쓰고, 공격 GA도 활성화마다 이 행의 공격 수치를 쓴다.
	 * 수치는 CSV(Content/RA/Data/<던전>/EnemyData.csv) → DataTable Reimport로 고친다. 비우면 BP 기본값과 InitStatsTable을 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Data", meta = (RowType = "/Script/RA.EnemyDataRow"))
	FDataTableRowHandle EnemyData;

	/**
	 * 보스 표시 (M3-1). 켜면 등록·사망 때 UEnemyEncounterSubsys::OnBossChanged를 보내 보스 체력 바가 뜨고 사라진다.
	 * 보스 배치는 던전 층 정의(FDungeonFloorDef::BossClass)가 정하고, 이 값은 표시·연출에만 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Boss")
	bool bIsBoss = false;

	/** 화면에 보일 이름 (보스 체력 바, 의뢰 처치 조건 문구) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Boss")
	FText DisplayName;

	/**
	 * 머리 위 체력 바 위젯 (WBP_Enemy_HealthBar, 2026-12-03 사용자 요청). 비우거나 bIsBoss면(보스는 화면 위 바) 띄우지 않는다.
	 * BeginPlay에서 HealthBarWidget에 넣고 SetTarget(자신). 죽으면 숨긴다
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|UI")
	TSubclassOf<UCombatHealthBarWdgt> HealthBarWidgetClass;

	/**
	 * 기본 애니메이션(대기·이동·사망, 2026-12-11). IdleAnimation이 있으면 BeginPlay에서 메시의 애님 클래스를
	 * UEnemyAnimInst로 바꾼다. 비우면 메시에 지정한 애님 BP를 그대로 쓴다(예전 적 BP 호환).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Animation")
	FEnemyAnimSet AnimSet;

	/** 손에 든 무기 같은 장식 메시(충돌 없음). 비우면 보이지 않는다. 위치는 HeldMeshSocket 기준 이 컴포넌트의 상대 변환 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Animation")
	TObjectPtr<UStaticMeshComponent> HeldMesh;

	/** HeldMesh를 붙일 메시 소켓·뼈 이름. 없으면 메시 원점 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Animation")
	FName HeldMeshSocket;

	/** 캡슐 꼭대기에서 체력 바까지의 높이(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|UI")
	float HealthBarHeight = 40.f;

	/** 화면 공간 위젯 컴포넌트 (HealthBarWidgetClass) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|UI")
	TObjectPtr<UWidgetComponent> HealthBarWidget;

	/**
	 * 체력 비율 연출 (M3-2, 사용자 요청 12-02: 거대 거미 체력 절반 이하 → 방 가운데로 뛰어 옮긴 뒤 포효 시퀀스).
	 * 각 항목은 출정(이 액터)당 한 번 재생한다. 비우면 없음.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Cinematic")
	TArray<FEnemyHealthCinematic> HealthCinematics;

	/** 죽을 때 피드백 (이펙트·소리·셰이크, M3-2) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Feedback")
	FImpactFeedback DeathFeedback;

	/** 사망 후 액터를 지우기까지의 시간(초). 0 이하면 지우지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float DeathLifeSpan = 3.0f;

	/** 이 태그 중 하나라도 있으면 AI 행동·공격을 멈춘다 (기본 State.Staggered, Status.Stun, Status.Knockback, State.Dead) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI")
	FGameplayTagContainer ActionBlockedTags;

	/** AEnemyAIC가 빙의할 때 실행할 비헤이비어 트리 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** 플레이어를 감지하는 거리(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI", meta = (ClampMin = "0"))
	float DetectRadius = 1200.f;

	/** 감지한 목표를 놓치는 거리(cm). DetectRadius보다 크게 둔다 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI", meta = (ClampMin = "0"))
	float LoseTargetRadius = 1800.f;

	/** 공격을 시작하는 거리(cm, 캡슐 중심 간 수평 거리) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI", meta = (ClampMin = "0"))
	float AttackRange = 200.f;

	/** 감지에 시야(Visibility 채널 라인 트레이스)가 필요한지 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI")
	bool bRequireLineOfSight = true;

	/** 목표가 이 거리(cm)보다 가까우면 물러난다(BB TooClose). 0이면 물러나지 않는다. 거리 유지형(BT_Enemy_Ranged)이 쓴다 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI|Positioning", meta = (ClampMin = "0"))
	float RetreatDistance = 0.f;

	/** 물러날 때 목표에서 떨어질 거리(cm). UEnemyRepositionBTT KeepDistance */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI|Positioning", meta = (ClampMin = "0"))
	float KeepDistance = 400.f;

	/** 목표 둘레를 도는 반경(cm). 사거리(AttackRange) 안에 두면 쿨다운 동안 돌다가 공격한다. UEnemyRepositionBTT Orbit */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI|Positioning", meta = (ClampMin = "0"))
	float OrbitDistance = 200.f;

	/** 둘레를 한 번에 도는 각도(도). UEnemyRepositionBTT Orbit */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|AI|Positioning")
	float OrbitAngleStep = 60.f;

	/** 부산물 드롭 테이블 (행 구조 FEnemyDropRow). 비우면 드롭 없음 */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Drop", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.EnemyDropRow"))
	TObjectPtr<UDataTable> DropTable;

	/** 드롭 액터 클래스. 비우면 ALootDropAct */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Drop")
	TSubclassOf<ALootDropAct> DropActorClass;

	/** 드롭이 흩어지는 반경(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Drop", meta = (ClampMin = "0"))
	float DropScatterRadius = 80.f;

private:
	/** EnemyData 행을 능력치·AI·피격 반응에 적용한다(BeginPlay) */
	void ApplyEnemyData();

	void OnActionBlockedTagChanged(const FGameplayTag Tag, int32 NewCount);
	void OnActionBlocked();
	void OnHealthChangedForCinematic(const FOnAttributeChangeData& Data);
	TArray<bool> PlayedCinematics;
	void SpawnDrops();

	TWeakObjectPtr<AActor> CombatTarget;
	bool bDropsEnabled = true;
	bool bDiedWithOwner = false;
	TArray<TWeakObjectPtr<AEnemyChar>> LinkedMinions;
	bool bRegisteredToEncounter = false;
	FTimerHandle DeathReleaseTimer;
	void RestartAI();
	void StopAI();
};
