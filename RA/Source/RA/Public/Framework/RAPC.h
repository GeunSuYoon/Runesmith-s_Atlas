#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RAPC.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * 쿼터뷰 플레이어 컨트롤러.
 * - 이동: WASD. 카메라가 바라보는 방향(Yaw) 기준으로 이동한다.
 * - 회피: Ability.Dodge 태그 어빌리티를 활성화한다.
 * - 공격: Ability.Combo가 없으면 활성화하고, 진행 중이면 Event.Input.Attack을 보내 다음 타를 예약한다.
 * 입력 에셋은 블루프린트 기본값에서 지정한다.
 */
UCLASS(abstract)
class RA_API ARAPC : public APlayerController
{
	GENERATED_BODY()

public:
	ARAPC();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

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
};
