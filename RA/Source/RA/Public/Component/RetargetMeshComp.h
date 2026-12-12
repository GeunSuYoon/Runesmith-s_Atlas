#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "RetargetMeshComp.generated.h"

/**
 * 스켈레톤이 다른 메시를 부모 스켈레탈 메시(리더)의 애니메이션으로 움직이는 겉모습 메시 (2026-12-12, 사용자 요청).
 * 리더(캐릭터 메시)는 그대로 애니메이션·몽타주·애님 노티파이를 돌리고 화면에서만 숨긴다. 이 컴포넌트는
 * URetargetPoseAnimInst로 매 프레임 리더의 뼈 회전을 같은 이름(또는 BoneMap) 뼈에 옮긴다.
 *
 * 동작 계약
 * - 스켈레탈 메시가 비어 있으면 아무 일도 하지 않는다(리더가 그대로 보인다).
 * - 메시가 있으면 BeginPlay(또는 처음 필요할 때)에 InitializeRetarget:
 *   부모가 USkeletalMeshComponent면 리더로 삼고, 애님 클래스를 URetargetPoseAnimInst로, 리더 틱 다음에 틱하게,
 *   리더는 bHideLeaderMesh면 SetHiddenInGame(자식 전파 없음)·보이지 않아도 뼈 갱신·LOD 0 고정.
 * - 회전: 겉모습 뼈 컴포넌트 공간 회전 = 리더 뼈 회전 × 리더 기준 자세 회전⁻¹ × 겉모습 기준 자세 회전.
 *   짝이 없는 뼈는 기준 자세 그대로 부모를 따라간다.
 * - 위치: TranslatedBones(기본 pelvis)만 리더가 기준 자세에서 움직인 만큼 키 비율로 옮긴다. 나머지는 기준 자세 길이.
 * - 코드에 메시·뼈 이름 상수가 없다(기본값만 BP에서 바꾼다).
 */
UCLASS(ClassGroup = (Rendering), meta = (BlueprintSpawnableComponent))
class RA_API URetargetMeshComp : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	URetargetMeshComp(const FObjectInitializer& ObjectInitializer);

	/** 이 메시 뼈 이름 → 리더 뼈 이름. 없는 뼈는 같은 이름을 찾는다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retarget")
	TMap<FName, FName> BoneMap;

	/** 리더가 기준 자세에서 옮긴 만큼 위치를 따라갈 뼈(이 메시 뼈 이름) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retarget")
	TArray<FName> TranslatedBones;

	/** 키 비율을 잴 뼈(이 메시 뼈 이름, 리더 쪽은 BoneMap으로 찾는다). 없으면 비율 1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retarget")
	FName HeightReferenceBone = TEXT("pelvis");

	/** 켜면 리더 메시를 화면에서 숨긴다(애니메이션은 계속 돈다) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retarget")
	bool bHideLeaderMesh = true;

	/** 메시가 있고 리더를 찾았으면 true. 처음 부를 때 초기화한다 */
	bool IsRetargetActive();

	USkeletalMeshComponent* GetLeaderMesh() const { return LeaderMesh.Get(); }

	/**
	 * 리더의 소켓(또는 뼈)에 붙던 물건을 이 메시에 같은 손 방향으로 붙이는 방법.
	 * OutBone = 대응하는 이 메시 뼈, OutOffset = 그 뼈 기준 상대 변환(소켓 상대 변환 포함, 기준 자세 차이 보정).
	 * 붙일 변환 = 물건의 소켓 기준 오프셋 × OutOffset. 짝이 없으면 false.
	 */
	bool GetRetargetedAttach(FName LeaderSocketOrBone, FName& OutBone, FTransform& OutOffset);

	// 애님 인스턴스가 읽는 초기화 결과 (이 메시 메시뼈 인덱스 기준)
	const TArray<int32>& GetLeaderIndices() const { return LeaderIndices; }
	const TArray<FTransform>& GetLeaderRefComponentSpace() const { return LeaderRefCS; }
	const TArray<FTransform>& GetRefComponentSpace() const { return RefCS; }
	const TArray<bool>& GetTranslatedFlags() const { return TranslatedFlags; }
	float GetHeightScale() const { return HeightScale; }

protected:
	virtual void BeginPlay() override;

private:
	void InitializeRetarget();
	static void BuildRefComponentSpace(const FReferenceSkeleton& RefSkeleton, TArray<FTransform>& Out);
	int32 FindLeaderBone(FName OwnBone) const;

	TWeakObjectPtr<USkeletalMeshComponent> LeaderMesh;
	bool bInitialized = false;
	bool bActive = false;

	TArray<int32> LeaderIndices;
	TArray<FTransform> LeaderRefCS;	// 이 메시 뼈마다 짝 리더 뼈의 기준 자세 컴포넌트 공간
	TArray<FTransform> RefCS;
	TArray<bool> TranslatedFlags;
	float HeightScale = 1.f;
};
