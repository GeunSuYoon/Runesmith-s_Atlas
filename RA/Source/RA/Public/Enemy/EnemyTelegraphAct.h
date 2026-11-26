#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyTelegraphAct.generated.h"

class UStaticMeshComponent;

/**
 * 적 공격 경로 표시 (2026-11-26 사용자 결정). 공격 직전 바닥에 공격이 지나갈 직사각형 범위를 그린다.
 * UEnemyAttackGA가 움직임을 멈추고 조준을 고정하는 순간(뒷걸음이 끝날 때, 없으면 활성화 순간) UEnemyTelegraphSubsys로
 * 적 발밑에 스폰한다. 적에게 붙이지 않아 적이 밀리거나 움직여도 범위는 그 자리에 남는다.
 * 공격 판정 순간(돌진은 돌진이 끝날 때) 지운다. 범위 = 파생 GA의 GetTelegraphShape(시작 거리·길이·폭).
 * 메시·머티리얼·색은 BP(BP_Enemy_Telegraph) 기본값에서 정한다. ShapeMesh는 MeshSize × MeshSize 평면을 기준으로 늘린다.
 */
UCLASS()
class RA_API AEnemyTelegraphAct : public AActor
{
	GENERATED_BODY()

public:
	AEnemyTelegraphAct();

	/**
	 * 범위를 정한다. 액터 기준 앞쪽(+X)으로 Start부터 Length만큼, 폭 Width(cm). Duration = 공격까지 남은 시간(연출용).
	 */
	void SetShape(float Start, float Length, float Width, float Duration);

protected:
	/** 범위를 정한 직후 BP 연출(색 채우기 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Telegraph")
	void OnTelegraphShown(float Length, float Width, float Duration);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telegraph")
	TObjectPtr<UStaticMeshComponent> ShapeMesh;

	/** ShapeMesh 기본 크기(cm). 엔진 Plane = 100 */
	UPROPERTY(EditDefaultsOnly, Category = "Telegraph", meta = (ClampMin = "1"))
	float MeshSize = 100.f;

	/** 바닥에서 띄우는 높이(cm, 바닥과 겹쳐 깜빡이지 않게) */
	UPROPERTY(EditDefaultsOnly, Category = "Telegraph")
	float HeightOffset = 3.f;
};
