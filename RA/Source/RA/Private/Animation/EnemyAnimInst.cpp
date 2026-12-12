#include "Animation/EnemyAnimInst.h"

#include "AnimationRuntime.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "Enemy/EnemyChar.h"

namespace
{
	/** 시퀀스 하나를 Time에 뽑아 Ctx에 넣는다. 시퀀스가 없으면 기준 자세 */
	void EvaluateSequence(const UAnimSequenceBase* Sequence, double Time, bool bLoop, FPoseContext& Ctx)
	{
		if (!Sequence)
		{
			Ctx.ResetToRefPose();
			return;
		}

		const double Length = Sequence->GetPlayLength();
		double SampleTime = Time;
		if (Length > UE_KINDA_SMALL_NUMBER)
		{
			SampleTime = bLoop ? FMath::Fmod(Time, Length) : FMath::Min(Time, Length);
		}
		else
		{
			SampleTime = 0.0;
		}

		FAnimationPoseData PoseData(Ctx);
		Sequence->GetAnimationPose(PoseData, FAnimExtractContext(SampleTime, false, FDeltaTimeRecord(), bLoop));
	}

	void CopyPose(const FPoseContext& Source, FPoseContext& Dest)
	{
		Dest.Pose.CopyBonesFrom(Source.Pose);
		Dest.Curve.CopyFrom(Source.Curve);
		Dest.CustomAttributes.CopyFrom(Source.CustomAttributes);
	}

	/** 뼈 하나의 위치를 기준 자세로 되돌린다(bKeepHeight면 Z는 그대로) */
	void LockBoneTranslation(FPoseContext& Ctx, const FCompactPoseBoneIndex& Index, bool bKeepHeight)
	{
		if (!Index.IsValid() || !Ctx.Pose.IsValidIndex(Index))
		{
			return;
		}
		FTransform& BoneTransform = Ctx.Pose[Index];
		const FVector RefLocation = Ctx.Pose.GetRefPose(Index).GetTranslation();
		FVector Location = BoneTransform.GetTranslation();
		Location.X = RefLocation.X;
		Location.Y = RefLocation.Y;
		if (!bKeepHeight)
		{
			Location.Z = RefLocation.Z;
		}
		BoneTransform.SetTranslation(Location);
	}

	void LockBones(FPoseContext& Ctx, const FEnemyAnimSet& AnimSet)
	{
		if (!AnimSet.bLockRootTranslation)
		{
			return;
		}
		if (AnimSet.LockedBones.IsEmpty())
		{
			LockBoneTranslation(Ctx, FCompactPoseBoneIndex(0), AnimSet.bKeepLockedBoneHeight);
			return;
		}
		const FBoneContainer& Bones = Ctx.Pose.GetBoneContainer();
		for (const FName BoneName : AnimSet.LockedBones)
		{
			const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(BoneName);
			if (MeshIndex != INDEX_NONE)
			{
				LockBoneTranslation(Ctx, Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex)), AnimSet.bKeepLockedBoneHeight);
			}
		}
	}

	/** A와 B를 WeightOfA로 섞어 Out에 넣는다 */
	void BlendPoses(FPoseContext& A, FPoseContext& B, float WeightOfA, FPoseContext& Out)
	{
		const FAnimationPoseData PoseA(A);
		const FAnimationPoseData PoseB(B);
		FAnimationPoseData OutPose(Out);
		FAnimationRuntime::BlendTwoPosesTogether(PoseA, PoseB, WeightOfA, OutPose);
	}
}

void FEnemyAnimInstProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	if (const AEnemyChar* Enemy = InAnimInstance ? Cast<AEnemyChar>(InAnimInstance->GetOwningActor()) : nullptr)
	{
		AnimSet = Enemy->GetAnimSet();
		Speed = Enemy->GetVelocity().Size2D();
		bDead = Enemy->IsDead();
	}
}

void FEnemyAnimInstProxy::Update(float DeltaSeconds)
{
	const FName SlotName = AnimSet.MontageSlotName;
	if (!SlotName.IsNone())
	{
		if (!SlotInitCounter.IsSynchronized_Counter(GetSlotNodeInitializationCounter()))
		{
			SlotInitCounter.SynchronizeWith(GetSlotNodeInitializationCounter());
			RegisterSlotNodeWithAnimInstance(SlotName);
		}
		GetSlotWeight(SlotName, SlotNodeWeight, SourceWeight, TotalNodeWeight);
		UpdateSlotNodeWeight(SlotName, SlotNodeWeight, 1.f);
	}
	else
	{
		SlotNodeWeight = 0.f;
		SourceWeight = 1.f;
		TotalNodeWeight = 0.f;
	}

	IdleTime += DeltaSeconds;

	const float BlendRange = AnimSet.MoveBlendFullSpeed - AnimSet.MoveBlendStartSpeed;
	if (BlendRange > UE_KINDA_SMALL_NUMBER)
	{
		MoveWeight = FMath::Clamp((Speed - AnimSet.MoveBlendStartSpeed) / BlendRange, 0.f, 1.f);
	}
	else
	{
		MoveWeight = Speed > AnimSet.MoveBlendStartSpeed ? 1.f : 0.f;
	}

	float PlayRate = 1.f;
	if (AnimSet.MoveAnimSpeed > UE_KINDA_SMALL_NUMBER)
	{
		const float MinRate = FMath::Min(AnimSet.MinMovePlayRate, AnimSet.MaxMovePlayRate);
		const float MaxRate = FMath::Max(AnimSet.MinMovePlayRate, AnimSet.MaxMovePlayRate);
		PlayRate = FMath::Clamp(Speed / AnimSet.MoveAnimSpeed, MinRate, MaxRate);
	}
	MoveTime += DeltaSeconds * PlayRate;

	if (bDead && AnimSet.DeathAnimation)
	{
		DeathTime += DeltaSeconds;
		DeathWeight = AnimSet.DeathBlendTime > UE_KINDA_SMALL_NUMBER
			? FMath::Min(1.f, DeathWeight + DeltaSeconds / AnimSet.DeathBlendTime)
			: 1.f;
	}
	else
	{
		DeathTime = 0.0;
		DeathWeight = 0.f;
	}
}

bool FEnemyAnimInstProxy::Evaluate(FPoseContext& Output)
{
	// 1) 대기 ↔ 이동
	FPoseContext Base(Output);
	if (MoveWeight >= 1.f && AnimSet.MoveAnimation)
	{
		EvaluateSequence(AnimSet.MoveAnimation, MoveTime, true, Base);
	}
	else
	{
		EvaluateSequence(AnimSet.IdleAnimation, IdleTime, true, Base);
		if (MoveWeight > ZERO_ANIMWEIGHT_THRESH && AnimSet.MoveAnimation)
		{
			FPoseContext Move(Output);
			EvaluateSequence(AnimSet.MoveAnimation, MoveTime, true, Move);
			FPoseContext Blended(Output);
			BlendPoses(Base, Move, 1.f - MoveWeight, Blended);
			CopyPose(Blended, Base);
		}
	}

	// 2) 사망
	if (DeathWeight > ZERO_ANIMWEIGHT_THRESH && AnimSet.DeathAnimation)
	{
		FPoseContext Death(Output);
		EvaluateSequence(AnimSet.DeathAnimation, DeathTime, false, Death);
		if (DeathWeight >= 1.f)
		{
			CopyPose(Death, Base);
		}
		else
		{
			FPoseContext Blended(Output);
			BlendPoses(Base, Death, 1.f - DeathWeight, Blended);
			CopyPose(Blended, Base);
		}
	}

	// 3) 몽타주 슬롯 (엔진 FAnimNode_Slot::Evaluate_AnyThread와 같은 순서)
	if (SlotNodeWeight > ZERO_ANIMWEIGHT_THRESH && !AnimSet.MontageSlotName.IsNone())
	{
		const FAnimationPoseData SourcePoseData(Base);
		FAnimationPoseData OutputPoseData(Output);
		SlotEvaluatePose(AnimSet.MontageSlotName, SourcePoseData, SourceWeight, OutputPoseData, SlotNodeWeight, TotalNodeWeight);
	}
	else
	{
		CopyPose(Base, Output);
	}

	// 4) 뼈 수평 이동 고정 (메시가 캡슐에서 벗어나지 않게)
	LockBones(Output, AnimSet);

	return true;
}

FAnimInstanceProxy* UEnemyAnimInst::CreateAnimInstanceProxy()
{
	return new FEnemyAnimInstProxy(this);
}

void UEnemyAnimInst::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FEnemyAnimInstProxy*>(InProxy);
}

void UEnemyAnimInst::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const AEnemyChar* Enemy = Cast<AEnemyChar>(GetOwningActor());
	const bool bDead = Enemy && Enemy->IsDead();
	if (bDead && !bWasDead)
	{
		// 사망 애니메이션이 몽타주에 가리지 않게 한다
		StopAllMontages(0.1f);
	}
	bWasDead = bDead;
}
