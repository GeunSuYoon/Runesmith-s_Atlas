#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "CombatChar.generated.h"

class UAbilitySystemComponent;
class UStatAttrSet;
class UGameplayAbility;
class UGameplayEffect;
class UDataTable;
class UWeaponDefinitionDA;
class UHitReactComp;
struct FOnAttributeChangeData;

/**
 * 플레이어와 적이 공용으로 상속하는 전투 캐릭터 기반.
 * ASC와 UStatAttrSet을 직접 소유한다. (싱글 플레이라 PlayerState로 분리하지 않음)
 */
UCLASS(abstract)
class RA_API ACombatChar : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACombatChar();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UStatAttrSet* GetStatAttrSet() const { return StatAttrSet; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const;

	/** 현재 장착한 무기 정의. 콤보 공격 GA가 이 데이터를 읽는다. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	const UWeaponDefinitionDA* GetEquippedWeapon() const { return EquippedWeapon; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetEquippedWeapon(UWeaponDefinitionDA* NewWeapon) { EquippedWeapon = NewWeapon; }

	/** 피격 반응(경직·밀림·몽타주·히트 스톱·무적·깜빡임). 수치는 BP 기본값의 이 컴포넌트 설정 (M2-4) */
	UHitReactComp* GetHitReactComp() const { return HitReactComp; }

	/**
	 * 마지막으로 체력을 깎은 피해의 공격자 (M2-4, 본문 T014).
	 * OnHealthChanged에서 새 값이 이전 값보다 작고 Data.GEModData가 있으면
	 * Data.GEModData->EffectSpec.GetContext().GetOriginalInstigator()로 갱신한다. HandleDeath보다 먼저 갱신된다.
	 * 룬 효과 액터·지속 피해도 주인 ASC로 GE를 걸어서 Instigator = 룬 주인이다.
	 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	AActor* GetLastDamageInstigator() const { return LastDamageInstigator.Get(); }

protected:
	virtual void BeginPlay() override;

	/** 체력이 0이 되었을 때 한 번 호출된다. 파생 클래스에서 사망·구출 처리를 구현한다. */
	virtual void HandleDeath();

	/** 능력치 초깃값 테이블. 행 이름은 "StatAttrSet.<속성 이름>" 형식이다. (예: StatAttrSet.MaxHealth) */
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TObjectPtr<UDataTable> InitStatsTable;

	/** 시작할 때 부여하는 어빌리티 */
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	/** 시작할 때 장착하는 무기 */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UWeaponDefinitionDA> EquippedWeapon;

	/** 시작할 때 적용하는 GE (패시브, 초기 버프 등) */
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	/**
	 * 시작할 때 ASC에 붙이는 루스 태그 (진영 Team.Player / Team.Enemy 등, M2-1).
	 * InitializeAbilitySystem에서 InitAbilityActorInfo 직후 AddLooseGameplayTags로 붙인다.
	 * 룬 효과 액터·후속 효과가 대상 태그 조건으로 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	FGameplayTagContainer DefaultOwnedTags;

private:
	void InitializeAbilitySystem();
	void OnHealthChanged(const FOnAttributeChangeData& Data);
	void OnMoveSpeedChanged(const FOnAttributeChangeData& Data);

	UPROPERTY(VisibleAnywhere, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComp;

	UPROPERTY()
	TObjectPtr<UStatAttrSet> StatAttrSet;

	UPROPERTY(VisibleAnywhere, Category = "Combat")
	TObjectPtr<UHitReactComp> HitReactComp;

	TWeakObjectPtr<AActor> LastDamageInstigator;
};
