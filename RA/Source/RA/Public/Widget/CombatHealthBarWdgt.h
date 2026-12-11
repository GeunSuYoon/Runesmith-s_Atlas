#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayEffectTypes.h"
#include "CombatHealthBarWdgt.generated.h"

class UAbilitySystemComponent;
class UProgressBar;
class UTextBlock;

/**
 * 체력 바 하나 (2026-12-03 사용자 요청: 플레이어 체력 HUD·적 체력 위젯). 대상 액터 ASC의 UStatAttrSet을 보여 준다.
 * - 플레이어 HUD(WBP_HUD_PlayerHealth): bFollowOwningPawn = true, ARAPC::HUDWidgetClasses로 띄운다. 소유 폰이 바뀌면 다시 묶는다.
 * - 적 머리 위(WBP_Enemy_HealthBar): AEnemyChar::HealthBarWidget(화면 공간 위젯 컴포넌트)이 SetTarget(자신)을 부른다.
 *
 * 동작 계약
 * - SetTarget: 이전 구독 해제 → 대상 ASC의 Health·MaxHealth·Shield 변경 델리게이트 구독 → UpdateBar. nullptr이면 해제만.
 * - UpdateBar: HealthBar = Health / MaxHealth, ShieldBar(있으면) = Shield / MaxHealth(방어막이 0이면 숨김),
 *   HealthText(있으면) = HealthFormat({Health} {MaxHealth} {Shield}, 올림 정수). 대상이 State.Dead면 bHideWhenDead일 때 숨긴다.
 * - 대상에 묶여 있는데 최대 체력이 아직 0이면(폰 BeginPlay의 능력치 초기화 전, 2026-12-03 "0/0" 수정) 매 틱 UpdateBar를 다시 부른다.
 * - NameText(있으면, 2026-12-12 사용자 요청): SetTarget 때 대상이 AEnemyChar면 GetEnemyDisplayName, 아니면 숨긴다.
 * - 마우스를 받지 않는다(HitTestInvisible). 수치·문구·색은 WBP 기본값에서 바꾼다.
 */
UCLASS(Abstract)
class RA_API UCombatHealthBarWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetTarget(AActor* InTarget);

	UFUNCTION(BlueprintPure, Category = "Health")
	AActor* GetTarget() const { return Target.Get(); }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void UpdateBar();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ShieldBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	/** 대상 이름 (적 머리 위 체력 바: AEnemyChar::GetEnemyDisplayName) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** {Health} {MaxHealth} {Shield} */
	UPROPERTY(EditDefaultsOnly, Category = "Health|Text")
	FText HealthFormat = NSLOCTEXT("Health", "Format", "{Health} / {MaxHealth}");

	/** true면 소유 플레이어의 폰을 따라 묶는다 (플레이어 HUD) */
	UPROPERTY(EditDefaultsOnly, Category = "Health")
	bool bFollowOwningPawn = false;

	/** true면 대상이 죽으면 바 전체를 숨긴다 (적 머리 위) */
	UPROPERTY(EditDefaultsOnly, Category = "Health")
	bool bHideWhenDead = false;

private:
	void Unbind();
	void HandleAttributeChanged(const FOnAttributeChangeData& Data);

	TWeakObjectPtr<AActor> Target;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	FDelegateHandle HealthHandle;
	FDelegateHandle MaxHealthHandle;
	FDelegateHandle ShieldHandle;

	/** 마지막으로 그린 최대 체력. 0이면 아직 능력치 초기화 전(InitStats는 변경 델리게이트를 부르지 않는다)이라 NativeTick에서 다시 읽는다 */
	float ShownMaxHealth = 0.f;
};
