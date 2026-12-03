#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DamageNumberWdgt.generated.h"

class UTextBlock;

/**
 * 맞은 자리에 떠오르는 피해 숫자 하나 (2026-12-03 사용자 요청: 적을 때릴 때 준 피해를 보여 준다, WBP_HUD_DamageNumber).
 * ARAPC::ShowDamageNumber가 만들어 뷰포트에 올린다. ACombatChar(bShowDamageNumbers)가 피해를 받을 때 부른다.
 *
 * 동작 계약
 * - Setup(월드 위치, 피해량): DamageText = DamageFormat({Damage}, 올림 정수), 가로로 ±RandomOffsetX 흩뜨린다.
 * - NativeTick: 월드 위치를 화면에 투영하고 RiseSpeed(px/초)만큼 위로 올리며, Lifetime 뒤쪽 FadeRatio 구간에서 투명해진다.
 *   Lifetime이 지나거나 화면 밖이면 스스로 뷰포트에서 빠진다. 마우스를 받지 않는다.
 */
UCLASS(Abstract)
class RA_API UDamageNumberWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FVector& InWorldLocation, float Damage);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DamageText;

	/** {Damage} */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber")
	FText DamageFormat = NSLOCTEXT("DamageNumber", "Format", "{Damage}");

	/** 떠 있는 시간(초) */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber", meta = (ClampMin = "0.05"))
	float Lifetime = 0.8f;

	/** 위로 올라가는 속도 (화면 px/초) */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber")
	float RiseSpeed = 80.f;

	/** 가로로 흩뜨리는 최대 거리 (화면 px) */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber", meta = (ClampMin = "0"))
	float RandomOffsetX = 24.f;

	/** Lifetime 중 마지막 이 비율 동안 투명해진다 */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber", meta = (ClampMin = "0", ClampMax = "1"))
	float FadeRatio = 0.4f;

private:
	void UpdatePosition();

	FVector WorldLocation = FVector::ZeroVector;
	float OffsetX = 0.f;
	float Age = 0.f;
};
