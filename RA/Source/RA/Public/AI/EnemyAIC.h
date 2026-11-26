#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIC.generated.h"

/**
 * 적 공용 AI 컨트롤러 (M2-4, 본문 T015).
 * AI 방식은 BehaviorTree다(BT 노드 접미사 BTT·BTD·BTS가 규칙에 있고, 에디터 MCP BehaviorTree 도구로 에셋을 만든다).
 * 종별 차이는 BT 에셋(구조)과 AEnemyChar의 AI 수치(감지·사거리)로 둔다.
 *
 * 동작 계약
 * - OnPossess: 폰이 AEnemyChar이고 GetBehaviorTree()가 있으면 RunBehaviorTree. (BT 에셋이 블랙보드를 정한다. 표준 BB_Enemy 키는
 *   Architecture.md "적 AI" 표)
 * - OnUnPossess: BrainComponent가 있으면 StopLogic.
 * - 내비게이션: 던전 모듈은 런타임에 스폰되므로 프로젝트 설정 RuntimeGeneration = Dynamic(DefaultEngine.ini에 이미 있음)과
 *   레벨의 NavMeshBoundsVolume(격자 전체를 덮는 크기)이 필요하다. 이동은 BT의 MoveTo 표준 노드로 한다.
 * - 회전: 목표 바라보기는 UEnemyTargetBTS가 SetFocus/ClearFocus로 정한다(공격 중에는 바꾸지 않는다).
 */
UCLASS()
class RA_API AEnemyAIC : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIC();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
};
