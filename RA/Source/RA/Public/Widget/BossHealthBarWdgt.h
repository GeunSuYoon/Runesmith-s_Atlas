#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayEffectTypes.h"
#include "BossHealthBarWdgt.generated.h"

class AEnemyChar;
class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * 화면 위 보스 체력 바 (M3-1, WBP_HUD_BossBar, 본문 T034, 2026-12-02 사용자 결정). PC_Player의 HUDWidgetClasses로 늘 만들어 둔다.
 *
 * 동작 계약
 * - NativeConstruct: UEnemyEncounterSubsys::OnBossChanged 구독(NativeDestruct에서 해제·UnbindBoss) → GetActiveBoss가 있으면 BindBoss, 없으면 숨김.
 * - OnBossChanged(보스, true) → BindBoss(보스). (보스, false)이고 지금 묶인 보스면 UnbindBoss → 다른 GetActiveBoss가 있으면 그것, 없으면 숨김.
 * - BindBoss: 이전 구독 해제 → 보스 ASC의 UStatAttrSet Health·MaxHealth GetGameplayAttributeValueChangeDelegate 구독 →
 *   BossNameText = GetEnemyDisplayName → UpdateBar → BarRoot(없으면 자신) 보이기 → OnBossShown(BP).
 * - UpdateBar: HealthBar 퍼센트 = Health / MaxHealth(MaxHealth <= 0이면 0), HealthText(있으면) = HealthFormat({Health} {MaxHealth}, 올림 정수).
 * - UnbindBoss: 구독 해제, 숨김, OnBossHidden(BP).
 * - 마우스를 받지 않는다(HitTestInvisible).
 */
UCLASS(Abstract)
class RA_API UBossHealthBarWdgt : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	void BindBoss(AEnemyChar* Boss);
	void UnbindBoss();
	void UpdateBar();

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss")
	void OnBossShown();

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss")
	void OnBossHidden();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> BarRoot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BossNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	/** {Health} {MaxHealth} */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Text")
	FText HealthFormat = NSLOCTEXT("Boss", "Health", "{Health} / {MaxHealth}");

private:
	UFUNCTION()
	void HandleBossChanged(AEnemyChar* Boss, bool bAlive);

	void HandleAttributeChanged(const FOnAttributeChangeData& Data);

	TWeakObjectPtr<AEnemyChar> BoundBoss;
	FDelegateHandle HealthChangedHandle;
	FDelegateHandle MaxHealthChangedHandle;
};
