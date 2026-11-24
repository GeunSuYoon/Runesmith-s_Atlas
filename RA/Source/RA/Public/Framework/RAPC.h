#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "RAPC.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * 쿼터뷰 플레이어 컨트롤러.
 * - 이동: WASD. 카메라가 바라보는 방향(Yaw) 기준으로 이동한다.
 * - 회피: Ability.Dodge 태그 어빌리티를 활성화한다.
 * - 공격: 모든 공격 공통 규칙. 클릭한 순간의 커서 방향으로 나가고, 그 타가 끝날 때까지 방향이 고정된다.
 *   Ability.Combo가 없으면 폰을 커서 방향으로 돌린 뒤 활성화한다(활성화되면 GA가 State.AimLocked로 고정).
 *   진행 중이면 Event.Input.Attack을 보내 다음 타를 예약한다. 이때 EventMagnitude에 클릭 순간의 커서 Yaw(도)를 담는다.
 * - 조준: State.AimLocked 등 FaceCursorBlockedTags가 없으면 매 프레임 커서가 가리키는 지면 지점
 *   (폰 높이의 수평면)을 향해 폰을 돌린다. 회피 중에도 돈다.
 * 입력 에셋과 조준 설정은 블루프린트 기본값에서 지정한다.
 */
UCLASS(abstract)
class RA_API ARAPC : public APlayerController
{
	GENERATED_BODY()

public:
	ARAPC();

	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** true면 폰이 항상 마우스 커서 방향을 바라본다 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	bool bFaceCursor = true;

	/** 커서 방향으로 도는 속도 (도/초). 0이면 즉시 돈다 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0"))
	float FaceCursorRotationRate = 0.f;

	/** 폰의 ASC에 이 태그 중 하나라도 있으면 커서 방향으로 돌지 않는다 (기본값 State.AimLocked = 공격 중 방향 고정) */
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	FGameplayTagContainer FaceCursorBlockedTags;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Vector2D. X = 오른쪽, Y = 앞쪽 */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

private:
	void OnMove(const FInputActionValue& Value);
	void OnDodge();
	void OnAttack();

	/** 커서가 가리키는 지면 지점으로 폰을 돌린다. */
	void UpdateFaceCursor(float DeltaTime);

	/** 폰에서 커서가 가리키는 지면 지점(폰 높이의 수평면)으로 향하는 Yaw(도). 구할 수 없으면 false. */
	bool GetCursorAimYaw(float& OutYaw) const;
};
