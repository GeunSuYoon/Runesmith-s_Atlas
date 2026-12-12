#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/FeedbackData.h"
#include "WeaponDefinitionDA.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UGameplayEffect;
class UStaticMesh;
class USkeletalMesh;
class UTexture2D;

/** 콤보 한 타의 설정 */
USTRUCT(BlueprintType)
struct FWeaponComboStep
{
	GENERATED_BODY()

	/** 콤보 몽타주에서 이 타가 시작하는 섹션 이름 (무기에 ComboMontage가 있을 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	FName SectionName;

	// ---- 타별 애니메이션 (무기에 ComboMontage가 없을 때, 2026-12-12) ----
	// 몽타주 섹션·애님 노티파이 없이 시퀀스 하나를 이 타로 재생하고, 판정과 다음 타 전환은 아래 시간(애니메이션 기준 초)으로 한다.

	/** 이 타의 애니메이션. 무기 슬롯(UWeaponDefinitionDA::StepAnimSlot)에 동적 몽타주로 재생한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation")
	TObjectPtr<UAnimSequenceBase> Animation;

	/** 재생 속도. 피니시 타는 여기에 FinisherAttackSpeed를 곱한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0.05"))
	float AnimPlayRate = 1.f;

	/** 애니메이션을 이 시간(초)부터 재생한다 (앞쪽 준비 동작을 건너뛸 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0"))
	float AnimStartTime = 0.f;

	/** 판정 시각(애니메이션 시간, 초). 몽타주의 Event.Combo.Hit 노티파이에 해당 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0"))
	float HitTime = 0.3f;

	/**
	 * 다음 타로 넘어갈 수 있는 시각(애니메이션 시간, 초). 몽타주의 Event.Combo.Next에 해당.
	 * 이 시각에 예약된 입력이 있으면 바로 다음 타, 이후 애니메이션이 끝나기 전에 들어온 입력도 바로 다음 타로 잇는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0"))
	float NextTime = 0.4f;

	/** 이 타 애니메이션이 섞여 들어오는 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0"))
	float AnimBlendInTime = 0.1f;

	/** 마지막 타로 끝날 때 섞여 나가는 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Animation", meta = (ClampMin = "0"))
	float AnimBlendOutTime = 0.2f;

	/** 피해 배율. 최종 피해 = 공격력 × 배율 × (1 - 대상 피해 감소) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.f;

	/** 판정 시작점: 캐릭터 앞쪽으로 떨어진 거리 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Hit", meta = (ClampMin = "0"))
	float HitForwardOffset = 0.f;

	/** 판정 길이: 시작점에서 앞쪽으로 쓸어 나가는 거리 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Hit", meta = (ClampMin = "0"))
	float HitRange = 0.f;

	/** 판정 구의 반지름 (cm). 넓은 휘두르기는 크게, 찌르기는 작게 한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Hit", meta = (ClampMin = "0"))
	float HitRadius = 0.f;

	/** 3타 피니시 여부. true면 룬 훅 OnComboFinisherHit, false면 OnBasicHit을 보낸다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	bool bIsFinisher = false;

	/**
	 * 이 타에 맞은 대상이 밀리는 거리 배율. 밀리는 거리 = 대상 HitReactComp.PushDistance × 이 값(0이면 밀리지 않음).
	 * 피해 GE의 SetByCaller.PushScale로 넘긴다. 대상마다의 무게(기본 거리)는 대상 BP, 타마다의 세기는 여기서 정한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Hit", meta = (ClampMin = "0"))
	float PushScale = 1.f;

	/**
	 * 이 타가 시작할 때 조준 방향으로 짧게 대시하는 거리(cm). 0이면 없음 (창 3타 "짧게 대시하며 찌른다", M2-2).
	 * UComboAttackGA가 그 타의 섹션을 시작할 때 RootMotionSource_ConstantForce(DashDistance / DashDuration)로 민다(본문 T023).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Dash", meta = (ClampMin = "0"))
	float DashDistance = 0.f;

	/** 대시 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Dash", meta = (ClampMin = "0.01"))
	float DashDuration = 0.15f;

	// ---- 타격감 (이 타가 진영이 있는 적에게 하나라도 맞았을 때 휘두름당 한 번) ----

	/** 히트 스톱 길이(실제 시간, 초). 0이면 없음. UHitStopSubsys::RequestHitStop */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact", meta = (ClampMin = "0"))
	float ImpactHitStopDuration = 0.f;

	/** 히트 스톱 동안 전역 시간 배율 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact", meta = (ClampMin = "0.01", ClampMax = "1"))
	float ImpactHitStopTimeDilation = 0.1f;

	/** 카메라 줌: 카메라 붐 길이를 이 비율만큼 당긴다(0.1 = 10% 가까이). 0이면 없음. APlayerChar::PlayImpactZoom */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact", meta = (ClampMin = "0", ClampMax = "0.9"))
	float ImpactCameraZoomRatio = 0.f;

	/** 줌이 당겨지는 시간(실제 시간, 초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact", meta = (ClampMin = "0"))
	float ImpactCameraZoomInTime = 0.05f;

	/** 당긴 줌이 원래대로 돌아오는 시간(실제 시간, 초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact", meta = (ClampMin = "0"))
	float ImpactCameraZoomOutTime = 0.25f;

	/**
	 * 휘두름당 한 번 피드백 (M3-2, 본문 T036). 히트 스톱·줌과 같은 조건·같은 때(진영이 있는 적에게 하나라도 맞음),
	 * 위치 = 처음 맞은 대상 위치, 회전 = 공격자 회전. 셰이크는 여기(강한 타)에만 넣는다(사용자 결정 12-02).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact")
	FImpactFeedback ImpactFeedback;

	/** 대상 하나를 맞힐 때마다 피드백 (M3-2, 본문 T036). ASC가 있는 모든 맞은 대상(벽 포함), 위치 = 대상 위치. 보통 이펙트·소리만 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Impact")
	FImpactFeedback HitFeedback;

	/**
	 * 휘두를 때마다(맞든 안 맞든) 판정 시각에 재생하는 피드백 (2026-12-12 사용자 요청: 망치 3타 범위 이펙트).
	 * 위치 = 판정 범위 가운데의 바닥(EffectOffset을 더함), 회전 = 공격자 회전.
	 * SwingEffectBaseRadius > 0이면 이펙트 크기를 판정 범위에 맞춘다(EffectScale에 곱함).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Swing")
	FImpactFeedback SwingFeedback;

	/**
	 * SwingFeedback 이펙트가 배율 1일 때 퍼지는 반지름(cm). 판정 범위(앞뒤 길이 = HitRange + 2 × HitRadius, 폭 = 2 × HitRadius)를
	 * 덮는 반지름 ÷ 이 값을 이펙트 배율에 곱한다. 0이면 크기를 맞추지 않고 EffectScale 그대로 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Swing", meta = (ClampMin = "0"))
	float SwingEffectBaseRadius = 0.f;

	/** 켜면 앞뒤(판정 길이)와 좌우(판정 폭)를 따로 맞춰 이펙트를 늘인다. 끄면 범위를 덮는 원 크기로 고르게 키운다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Swing")
	bool bStretchSwingEffect = false;
};

/**
 * 무기 정의. 무기마다 에셋 하나를 만든다. (DA_Weapon_Hammer, DA_Weapon_Spear ...)
 * 콤보 로직은 UComboAttackGA가 공통으로 처리하고, 무기별 차이는 이 데이터로만 둔다.
 */
UCLASS(BlueprintType)
class RA_API UWeaponDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	/** 거점 장착 화면·소켓 표시 아이콘 (M2-2) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UTexture2D> Icon;

	/** 손에 드는 스태틱 메시. SkeletalMesh가 있으면 그쪽을 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** 손에 드는 스켈레탈 메시 (외부 무기 에셋이 스켈레탈 메시일 때). 있으면 Mesh보다 먼저 쓴다 (2026-12-11) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	/** 메시를 붙일 캐릭터 소켓 이름. 비우면 캐릭터 BP의 기본 무기 소켓(APlayerChar::DefaultWeaponSocket) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName AttachSocketName;

	/** 소켓 기준 무기 메시의 상대 위치·회전·크기 (손잡이 맞추기) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FTransform AttachOffset;

	/**
	 * 콤보 몽타주. 각 타는 Steps의 SectionName 섹션으로 나뉜다.
	 * 비우면 타별 애니메이션(FWeaponComboStep::Animation)으로 재생한다. 그때는 모든 타에 Animation이 있어야 공격할 수 있다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TObjectPtr<UAnimMontage> ComboMontage;

	/** 타별 애니메이션을 재생할 애님 슬롯 (ComboMontage가 없을 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	FName StepAnimSlot = TEXT("DefaultSlot");

	/** 콤보를 타별 애니메이션으로 재생하는지 (ComboMontage가 없고 모든 타에 Animation이 있다) */
	bool UsesStepAnimations() const;

	/** 공격할 수 있는 콤보 데이터인지 (몽타주 또는 모든 타의 애니메이션, 타가 하나 이상) */
	bool HasPlayableCombo() const;

	/** 콤보 순서대로의 타 설정 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TArray<FWeaponComboStep> Steps;

	/**
	 * 콤보 몽타주의 루트 모션(공격 중 앞으로 나가는 이동)을 적용할지. false면 콤보 동안 애님 인스턴스의 루트 모션을 무시해
	 * 제자리에서 공격한다(UComboAttackGA). 회피의 루트 모션 소스(UDodgeGA)에는 영향이 없다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	bool bApplyRootMotion = false;

	/** 적중 시 대상에게 적용할 피해 GE (UStatDamageEC를 실행하는 GE) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TSubclassOf<UGameplayEffect> DamageEffect;
};
