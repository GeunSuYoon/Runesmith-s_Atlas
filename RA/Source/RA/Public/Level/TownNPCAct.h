#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TownNPCAct.generated.h"

class UAnimSequenceBase;
class URetargetMeshComp;

/**
 * 거점에 세워 두는 NPC 한 명 (2026-12-13, 거점 꾸미기: 상점 주인).
 * 상호작용은 하지 않는다(시설 화면은 옆의 ATownFacilityAct가 연다). 충돌도 없다.
 *
 * 동작 계약
 * - BodyMesh(마네킹, 숨김)가 BeginPlay에 IdleAnimation을 반복 재생한다(애님 BP 없음).
 * - AppearanceMesh(URetargetMeshComp)에 다른 스켈레톤 메시를 넣으면 마네킹 포즈를 따라 그 메시가 보인다(플레이어와 같은 방식).
 *   비우면 마네킹이 그대로 보인다.
 * - 메시·애니메이션·뼈 짝(BoneMap)은 레벨 인스턴스나 BP 기본값에서 바꾼다.
 */
UCLASS()
class RA_API ATownNPCAct : public AActor
{
	GENERATED_BODY()

public:
	ATownNPCAct();

protected:
	virtual void BeginPlay() override;

	/** 반복 재생할 대기 애니메이션 (BodyMesh 스켈레톤용) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town NPC")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(VisibleAnywhere, Category = "Town NPC")
	TObjectPtr<USceneComponent> Root;

	/** 애니메이션을 돌리는 마네킹 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town NPC", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	/** 보이는 겉모습 메시 (비우면 마네킹이 보인다) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town NPC", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URetargetMeshComp> AppearanceMesh;
};
