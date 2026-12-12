#include "Animation/RetargetPoseAnimInst.h"

#include "Animation/AnimNodeBase.h"
#include "Component/RetargetMeshComp.h"

void FRetargetPoseAnimInstProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	bValid = false;
	URetargetMeshComp* Comp = InAnimInstance ? Cast<URetargetMeshComp>(InAnimInstance->GetSkelMeshComponent()) : nullptr;
	const USkeletalMeshComponent* Leader = (Comp && Comp->IsRetargetActive()) ? Comp->GetLeaderMesh() : nullptr;
	if (!Leader)
	{
		return;
	}

	if (LeaderIndices.Num() != Comp->GetLeaderIndices().Num())
	{
		LeaderIndices = Comp->GetLeaderIndices();
		LeaderRefCS = Comp->GetLeaderRefComponentSpace();
		RefCS = Comp->GetRefComponentSpace();
		TranslatedFlags = Comp->GetTranslatedFlags();
		HeightScale = Comp->GetHeightScale();
	}
	LeaderPose = Leader->GetComponentSpaceTransforms();
	bValid = LeaderPose.Num() > 0;
}

bool FRetargetPoseAnimInstProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	if (!bValid)
	{
		return true;
	}

	FCompactPose& Pose = Output.Pose;
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	TArray<FTransform> ComponentSpace;
	ComponentSpace.SetNum(Pose.GetNumBones());

	for (const FCompactPoseBoneIndex BoneIndex : Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex ParentIndex = Pose.GetParentBoneIndex(BoneIndex);
		const FTransform ParentCS = ParentIndex.IsValid() ? ComponentSpace[ParentIndex.GetInt()] : FTransform::Identity;
		const FTransform& RefLocal = Pose.GetRefPose(BoneIndex);

		const int32 MeshIndex = Bones.MakeMeshPoseIndex(BoneIndex).GetInt();
		const int32 LeaderIndex = LeaderIndices.IsValidIndex(MeshIndex) ? LeaderIndices[MeshIndex] : INDEX_NONE;

		FTransform Local = RefLocal;
		if (LeaderIndex != INDEX_NONE && LeaderPose.IsValidIndex(LeaderIndex))
		{
			const FTransform& Leader = LeaderPose[LeaderIndex];
			const FQuat DesiredRotation = Leader.GetRotation() * LeaderRefCS[MeshIndex].GetRotation().Inverse() * RefCS[MeshIndex].GetRotation();
			Local.SetRotation((ParentCS.GetRotation().Inverse() * DesiredRotation).GetNormalized());

			if (TranslatedFlags[MeshIndex])
			{
				const FVector LeaderDelta = Leader.GetLocation() - LeaderRefCS[MeshIndex].GetLocation();
				const FVector DesiredLocation = RefCS[MeshIndex].GetLocation() + LeaderDelta * HeightScale;
				Local.SetTranslation(ParentCS.InverseTransformPosition(DesiredLocation));
			}
		}

		Pose[BoneIndex] = Local;
		ComponentSpace[BoneIndex.GetInt()] = Local * ParentCS;
	}
	return true;
}

FAnimInstanceProxy* URetargetPoseAnimInst::CreateAnimInstanceProxy()
{
	return new FRetargetPoseAnimInstProxy(this);
}

void URetargetPoseAnimInst::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FRetargetPoseAnimInstProxy*>(InProxy);
}
