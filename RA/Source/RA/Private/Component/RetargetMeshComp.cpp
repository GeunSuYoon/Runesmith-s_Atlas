#include "Component/RetargetMeshComp.h"

#include "Animation/RetargetPoseAnimInst.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"

URetargetMeshComp::URetargetMeshComp(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	TranslatedBones.Add(TEXT("pelvis"));
}

void URetargetMeshComp::BeginPlay()
{
	Super::BeginPlay();
	InitializeRetarget();
}

bool URetargetMeshComp::IsRetargetActive()
{
	InitializeRetarget();
	return bActive;
}

void URetargetMeshComp::BuildRefComponentSpace(const FReferenceSkeleton& RefSkeleton, TArray<FTransform>& Out)
{
	const TArray<FTransform>& Local = RefSkeleton.GetRefBonePose();
	Out.SetNum(Local.Num());
	for (int32 Index = 0; Index < Local.Num(); ++Index)
	{
		const int32 Parent = RefSkeleton.GetParentIndex(Index);
		Out[Index] = Parent == INDEX_NONE ? Local[Index] : Local[Index] * Out[Parent];
	}
}

int32 URetargetMeshComp::FindLeaderBone(FName OwnBone) const
{
	const USkeletalMeshComponent* Leader = LeaderMesh.Get();
	const USkinnedAsset* LeaderAsset = Leader ? Leader->GetSkinnedAsset() : nullptr;
	if (!LeaderAsset || OwnBone.IsNone())
	{
		return INDEX_NONE;
	}
	const FName* Mapped = BoneMap.Find(OwnBone);
	return LeaderAsset->GetRefSkeleton().FindBoneIndex(Mapped ? *Mapped : OwnBone);
}

void URetargetMeshComp::InitializeRetarget()
{
	if (bInitialized)
	{
		return;
	}

	USkinnedAsset* OwnAsset = GetSkinnedAsset();
	USkeletalMeshComponent* Leader = Cast<USkeletalMeshComponent>(GetAttachParent());
	if (!OwnAsset || !Leader || !Leader->GetSkinnedAsset())
	{
		// 메시가 없으면 리더가 그대로 보인다. 에디터에서 메시를 나중에 넣는 경우를 위해 초기화 완료로 두지 않는다.
		return;
	}
	bInitialized = true;
	LeaderMesh = Leader;

	const FReferenceSkeleton& OwnRef = OwnAsset->GetRefSkeleton();
	const FReferenceSkeleton& LeaderRef = Leader->GetSkinnedAsset()->GetRefSkeleton();
	BuildRefComponentSpace(OwnRef, RefCS);
	TArray<FTransform> LeaderRefAll;
	BuildRefComponentSpace(LeaderRef, LeaderRefAll);

	const int32 NumBones = OwnRef.GetNum();
	LeaderIndices.Init(INDEX_NONE, NumBones);
	LeaderRefCS.Init(FTransform::Identity, NumBones);
	TranslatedFlags.Init(false, NumBones);
	int32 Matched = 0;
	for (int32 Index = 0; Index < NumBones; ++Index)
	{
		const FName BoneName = OwnRef.GetBoneName(Index);
		const int32 LeaderIndex = FindLeaderBone(BoneName);
		LeaderIndices[Index] = LeaderIndex;
		if (LeaderIndex != INDEX_NONE)
		{
			LeaderRefCS[Index] = LeaderRefAll[LeaderIndex];
			TranslatedFlags[Index] = TranslatedBones.Contains(BoneName);
			++Matched;
		}
	}

	HeightScale = 1.f;
	const int32 OwnHeightBone = OwnRef.FindBoneIndex(HeightReferenceBone);
	const int32 LeaderHeightBone = FindLeaderBone(HeightReferenceBone);
	if (OwnHeightBone != INDEX_NONE && LeaderHeightBone != INDEX_NONE)
	{
		const float LeaderHeight = LeaderRefAll[LeaderHeightBone].GetLocation().Z;
		if (FMath::Abs(LeaderHeight) > UE_KINDA_SMALL_NUMBER)
		{
			HeightScale = RefCS[OwnHeightBone].GetLocation().Z / LeaderHeight;
		}
	}

	bActive = Matched > 0;
	if (!bActive)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Retarget] %s: no bone of %s matches %s, retarget disabled"),
			*GetNameSafe(GetOwner()), *GetNameSafe(OwnAsset), *GetNameSafe(Leader->GetSkinnedAsset()));
		return;
	}

	// 리더는 보이지 않아도 매 프레임 뼈를 갱신하고, 이 메시는 그 다음에 틱한다.
	Leader->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Leader->SetForcedLOD(1);
	if (bHideLeaderMesh)
	{
		Leader->SetHiddenInGame(true, false);
	}
	AddTickPrerequisiteComponent(Leader);
	SetAnimInstanceClass(URetargetPoseAnimInst::StaticClass());

	UE_LOG(LogTemp, Log, TEXT("[Retarget] %s: %s follows %s (%d/%d bones, height x%.2f)"),
		*GetNameSafe(GetOwner()), *GetNameSafe(OwnAsset), *GetNameSafe(Leader->GetSkinnedAsset()), Matched, NumBones, HeightScale);
}

bool URetargetMeshComp::GetRetargetedAttach(FName LeaderSocketOrBone, FName& OutBone, FTransform& OutOffset)
{
	if (!IsRetargetActive())
	{
		return false;
	}
	USkeletalMeshComponent* Leader = LeaderMesh.Get();
	USkeletalMesh* LeaderAsset = Leader ? Cast<USkeletalMesh>(Leader->GetSkinnedAsset()) : nullptr;
	if (!LeaderAsset)
	{
		return false;
	}

	// 리더 쪽 뼈와 그 뼈 기준 소켓 변환
	FName LeaderBone = LeaderSocketOrBone;
	FTransform SocketLocal = FTransform::Identity;
	if (const USkeletalMeshSocket* Socket = LeaderAsset->FindSocket(LeaderSocketOrBone))
	{
		LeaderBone = Socket->BoneName;
		SocketLocal = Socket->GetSocketLocalTransform();
	}

	const FReferenceSkeleton& OwnRef = GetSkinnedAsset()->GetRefSkeleton();
	const int32 LeaderIndex = LeaderAsset->GetRefSkeleton().FindBoneIndex(LeaderBone);
	if (LeaderIndex == INDEX_NONE)
	{
		return false;
	}
	for (int32 Index = 0; Index < LeaderIndices.Num(); ++Index)
	{
		if (LeaderIndices[Index] != LeaderIndex)
		{
			continue;
		}
		// 이 뼈의 회전 = 리더 뼈 회전 × 리더 기준⁻¹ × 내 기준 이므로,
		// 같은 방향으로 붙이려면 상대 회전 = 내 기준⁻¹ × 리더 기준 × 소켓 회전 (위치도 같은 회전으로 옮긴다).
		const FQuat Correction = RefCS[Index].GetRotation().Inverse() * LeaderRefCS[Index].GetRotation();
		OutBone = OwnRef.GetBoneName(Index);
		OutOffset = FTransform(Correction * SocketLocal.GetRotation(), Correction.RotateVector(SocketLocal.GetLocation()), SocketLocal.GetScale3D());
		return true;
	}
	return false;
}
