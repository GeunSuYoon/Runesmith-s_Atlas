#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "TrainingZoneVol.generated.h"

class UTutorialDefinitionDA;
class UBoxComponent;

/**
 * 거점 훈련장 구역 (M3-2, 사용자 결정 12-02: 거점 안 구역, 언제든 들어가 전투를 연습한다, 새 게임이면 여기서 튜토리얼).
 * 거점 레벨에 놓는 볼륨 하나. 안에 허수아비 등 연습 대상을 같이 놓는다(레벨 배치, 코드 없음).
 *
 * 동작 계약 (본문 T037)
 * - 생성자: 브러시 컴포넌트 충돌 프로필 = "Trigger"(UCollisionProfile 이름, 폰과 겹침), bGenerateOverlapEvents = true. 게임에서 보이지 않는다.
 *   구역 판정은 ZoneBox(박스 컴포넌트, Trigger)로도 한다: 에디터 MCP로 스폰한 볼륨은 브러시 모양이 없어 겹침이 안 되므로(통합 때 확인),
 *   박스 크기 BoxExtent로 구역을 정한다. 에디터에서 브러시를 그린 볼륨이면 둘 중 어느 쪽에 겹쳐도 같은 이벤트가 온다.
 * - NotifyActorBeginOverlap: 로컬 플레이어 폰이 들어오면 그 ARAPC의 지금 값(IsCombatInputEnabled·IsMapInputEnabled)을 기억하고
 *   bEnableCombatInput면 SetCombatInputEnabled(true), bEnableMapInput면 SetMapInputEnabled(true).
 * - NotifyActorEndOverlap: 그 폰이 나가면 기억한 값으로 되돌린다.
 * - BeginPlay: TutorialDefinition이 있고 UTutorialSubsys::IsTutorialCompleted가 false면, 다음 틱부터 로컬 플레이어 폰이 생길 때까지
 *   (최대 TutorialStartTimeout초, 0.1초 간격) 기다린 뒤 폰을 TutorialStartPoint(비면 볼륨 중심, 높이는 폰의 지금 높이) 위치·회전으로
 *   TeleportTo하고 UTutorialSubsys::StartTutorial(TutorialDefinition, 폰). 폰이 볼륨 안으로 옮겨지므로 입력 켜기는 겹침이 처리한다.
 * - EndPlay: 타이머 정리.
 */
UCLASS()
class RA_API ATrainingZoneVol : public AVolume
{
	GENERATED_BODY()

public:
	ATrainingZoneVol();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

	/** 구역 판정 박스 (BoxExtent로 크기를 정한다, 기본 800×600×300 반경) */
	UPROPERTY(VisibleAnywhere, Category = "Training")
	TObjectPtr<UBoxComponent> ZoneBox;

	/** 안에 있는 동안 공격·회피·퀵슬롯 입력을 켠다 */
	UPROPERTY(EditAnywhere, Category = "Training")
	bool bEnableCombatInput = true;

	/** 안에 있는 동안 Tab(지도·배낭) 입력을 켠다 */
	UPROPERTY(EditAnywhere, Category = "Training")
	bool bEnableMapInput = true;

	/** 튜토리얼 정의 (DA_Tutorial_Training). 비우면 튜토리얼 없이 연습 구역만 */
	UPROPERTY(EditAnywhere, Category = "Training|Tutorial")
	TObjectPtr<UTutorialDefinitionDA> TutorialDefinition;

	/** 튜토리얼을 시작할 때 플레이어를 옮길 자리 (레벨에 놓은 TargetPoint 등). 비우면 볼륨 중심 */
	UPROPERTY(EditInstanceOnly, Category = "Training|Tutorial")
	TObjectPtr<AActor> TutorialStartPoint;

	/** 플레이어 폰을 기다리는 최대 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Training|Tutorial", meta = (ClampMin = "0"))
	float TutorialStartTimeout = 5.f;

private:
	void TryStartTutorial();

	FTimerHandle StartTimer;
	float StartWaited = 0.f;

	TWeakObjectPtr<APawn> InsidePawn;
	bool bSavedCombatInput = false;
	bool bSavedMapInput = false;
};
