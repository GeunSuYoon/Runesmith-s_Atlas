// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "PlayerChar.generated.h"

class UCameraComponent;
class USpringArmComponent;
class URuneCombatComp;
class UInventoryComp;
class UEquipmentComp;
class UStaticMeshComponent;
class URetargetMeshComp;

/**
 * 플레이어 캐릭터 (3인칭, 2026-12-03 사용자 결정: 쿼터뷰 → 마우스로 도는 3인칭).
 * - 카메라: CameraBoom(스프링 암)이 컨트롤러 회전(ARAPC가 마우스로 돌린다)을 따른다. 길이·높이(TargetOffset)·어깨 오프셋(SocketOffset)·
 *   지연은 BP_PlayerChar의 CameraBoom 기본값에서 바꾼다. 벽에 닿으면 스프링 암 충돌 검사로 카메라를 당긴다(12-03 사용자 요청).
 * - 방향: 이동 방향을 바라본다(CharacterMovement bOrientRotationToMovement, BP에서 끌 수 있다).
 *   State.AimLocked(공격 중 방향 고정)가 붙어 있는 동안은 이동 입력으로 돌지 않는다(BeginPlay에서 태그 이벤트 구독).
 *   공격 방향은 ARAPC가 카메라 Yaw로 정한다.
 * - 가림 숨기기 (2026-12-03 사용자 요청): 매 틱 카메라 → 캐릭터(붐 TargetOffset 높이)로 OccluderTraceChannel 구 스윕을 최대 MaxOccluders번 이어 하며
 *   막은 컴포넌트 중 폰이 아니고 맞은 면이 수직에 가까운(|법선 Z| <= OccluderMaxNormalZ, 바닥·천장 제외) 것을 SetHiddenInGame(true)로 숨긴다.
 *   더 이상 가리지 않으면 되돌린다. 원래 숨어 있던 컴포넌트는 건드리지 않는다. bHideCameraOccluders로 켠다(기본 꺼짐 — 스프링 암 충돌로 바꿈). EndPlay에 모두 되돌린다.
 */
UCLASS(abstract)
class APlayerChar : public ACombatChar
{
	GENERATED_BODY()

private:

	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** 룬 스택과 최초 발동 처리. 시작 룬(파쇄 등)은 블루프린트 기본값의 BaseRunes에 넣는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URuneCombatComp> RuneCombatComp;

	/** 탐사 배낭 + 안전 주머니 (M2-5) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInventoryComp> InventoryComp;

	/** 들고 있는 무기·방어구 인스턴스와 소켓 수 (M2-2) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEquipmentComp> EquipmentComp;

	/**
	 * 겉모습 메시 (2026-12-12). 스켈레탈 메시를 넣으면 캐릭터 메시(마네킹)는 숨고 애니메이션만 돌리며,
	 * 이 메시가 그 포즈를 따라 한다(스켈레톤이 달라도 된다). 무기도 이 메시의 손에 붙는다. 비우면 예전처럼 마네킹이 보인다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URetargetMeshComp> RetargetMesh;

	/** 장착 무기의 스태틱 메시 (UWeaponDefinitionDA::Mesh, 충돌 없음, 2026-12-11) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> WeaponStaticMesh;

	/** 장착 무기의 스켈레탈 메시 (UWeaponDefinitionDA::SkeletalMesh, 충돌 없음, 2026-12-11) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> WeaponSkeletalMesh;

public:

	/** Constructor */
	APlayerChar();

	/** Initialization */
	virtual void BeginPlay() override;

	/** Update */
	virtual void Tick(float DeltaSeconds) override;

	/** Returns the camera component **/
	UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent.Get(); }

	/** Returns the Camera Boom component **/
	USpringArmComponent* GetCameraBoom() const { return CameraBoom.Get(); }

	URuneCombatComp* GetRuneCombatComp() const { return RuneCombatComp.Get(); }
	UEquipmentComp* GetEquipmentComp() const { return EquipmentComp.Get(); }

	UInventoryComp* GetInventoryComp() const { return InventoryComp.Get(); }

	/**
	 * 타격감 카메라 줌. 카메라 붐 길이를 ZoomRatio만큼 InTime 동안 당겼다가 OutTime 동안 되돌린다(실제 시간, 히트 스톱 중에도 진행).
	 * 진행 중에 다시 부르면 원래 길이를 기준으로 처음부터 다시 한다. 수치는 무기 데이터(FWeaponComboStep::ImpactCameraZoom*)에서 온다.
	 */
	void PlayImpactZoom(float ZoomRatio, float InTime, float OutTime);

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** 카메라와 캐릭터 사이를 가리는 벽을 숨긴다 */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Occlusion")
	bool bHideCameraOccluders = false;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Occlusion")
	TEnumAsByte<ECollisionChannel> OccluderTraceChannel = ECC_Camera;

	/** 스윕 구 반지름 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Occlusion", meta = (ClampMin = "0"))
	float OccluderTraceRadius = 24.f;

	/** 한 틱에 숨길 수 있는 최대 컴포넌트 수 */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Occlusion", meta = (ClampMin = "1"))
	int32 MaxOccluders = 6;

	/** 맞은 면 법선의 |Z|가 이보다 크면(바닥·천장) 숨기지 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Occlusion", meta = (ClampMin = "0", ClampMax = "1"))
	float OccluderMaxNormalZ = 0.7f;

	/**
	 * 구출 사망 시작 (M2-6, 본문 T031). ACombatChar가 체력 0일 때 한 번 부른다(State.Dead는 이미 붙어 있다).
	 * 1. Super::HandleDeath
	 * 2. ASC 모든 어빌리티 취소, 이동 정지(StopMovementImmediately + DisableMovement), 메시는 그대로 둔다
	 * 3. 컨트롤러가 ARAPC면 HandlePawnDied (UI 닫기·입력 막기·쓰러짐 안내)
	 * 4. OnPlayerDied (BP 연출)
	 * 5. UExpeditionDS::RescueDelay 뒤(월드 타이머, 0이면 다음 틱) StartRescue
	 */
	virtual void HandleDeath() override;

	/** 장착 무기가 바뀌면 손의 무기 메시를 다시 붙인다 (RefreshWeaponVisual) */
	virtual void OnEquippedWeaponChanged() override;

	/**
	 * 무기 메시를 붙일 캐릭터 메시 소켓·뼈 이름. 무기 데이터의 AttachSocketName이 비었을 때 쓴다.
	 * 캐릭터 메시를 바꾸면 그 메시의 손 소켓으로 바꾼다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Weapon")
	FName DefaultWeaponSocket = TEXT("hand_r");

	/** 쓰러진 순간 BP 연출 (쓰러지는 몽타주·소리 등). 거점 이동은 C++가 한다 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rescue")
	void OnPlayerDied();

private:
	/**
	 * 장착 무기 메시 갱신: 무기 정의의 SkeletalMesh(있으면) 또는 Mesh를 동기 로드해 해당 컴포넌트에 넣고,
	 * 소켓(AttachSocketName, 비면 DefaultWeaponSocket)에 AttachOffset으로 붙인다. 다른 쪽 컴포넌트는 비운다.
	 * 무기가 없거나 메시가 없으면 둘 다 비운다. 캐릭터 메시에 소켓·뼈가 없으면 경고 로그.
	 * 겉모습 메시(RetargetMesh)가 켜져 있으면 그 소켓에 대응하는 겉모습 메시 뼈에 같은 방향으로 붙인다.
	 */
	void RefreshWeaponVisual();

	/** 구출: UExpeditionSubsys::FinishExpedition(this, false) (사망 정산 후 거점 레벨) */
	void StartRescue();

	FTimerHandle RescueTimerHandle;

	void UpdateImpactZoom();

	void UpdateCameraOccluders();
	void RestoreAllOccluders();

	/** 지금 숨겨 둔 컴포넌트 */
	TSet<TWeakObjectPtr<UPrimitiveComponent>> HiddenOccluders;

	/** State.AimLocked가 붙거나 떨어지면 이동 방향으로 도는 것을 끄고 켠다 */
	void HandleAimLockedChanged(const FGameplayTag Tag, int32 NewCount);

	/** BeginPlay 때 이동 컴포넌트의 bOrientRotationToMovement (BP 값) */
	bool bDefaultOrientToMovement = true;

	/** 줌을 시작하기 전 붐 길이 (진행 중일 때만 유효) */
	float ZoomBaseArmLength = 0.f;
	float ZoomRatio = 0.f;
	float ZoomInTime = 0.f;
	float ZoomOutTime = 0.f;
	/** 줌 시작 실제 시각(FPlatformTime::Seconds). 0보다 작으면 줌 없음 */
	double ZoomStartTime = -1.0;
};

