#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "Data/EquipmentData.h"
#include "EquipmentComp.generated.h"

class UArmorDefinitionDA;
class UWeaponDefinitionDA;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEquipmentChangedSignature);

/**
 * 던전에서 들고 있는 무기·방어구 (M2-2, 본문 T023). APlayerChar 기본 서브오브젝트.
 *
 * 동작 계약
 * - BeginPlay: UExpeditionSubsys::IsExpeditionActive()면 GetActiveLaunch()의 Weapon·Armor로, 아니면 bApplyTestLoadout일 때
 *   TestWeapon·TestArmor로 ApplyLoadout. 둘 다 아니면 아무것도 하지 않는다(캐릭터 BP 기본값 EquippedWeapon·BaseRunes 그대로,
 *   임시 소켓 제한 없음 — 이전 테스트 레벨 호환).
 *   ACombatChar::BeginPlay가 ASC·능력치를 먼저 초기화하므로 이 컴포넌트의 BeginPlay에서는 ASC를 바로 쓸 수 있다.
 * - ApplyLoadout(무기, 방어구):
 *   1) 이전 방어구 효과를 뗀다(RemoveArmorEffects: 걸어 둔 GE 핸들 제거, 루스 태그 제거, 칸 보너스 0).
 *   2) 무기: UWeaponDefinitionDA를 에셋 매니저로 찾아(없으면 경고 후 무기 건너뜀) 주인 ACombatChar::SetEquippedWeapon.
 *      영구 룬 Id들을 URuneDefinitionDA로 풀어(무효·없는 Id는 건너뜀) URuneCombatComp::SetBaseRunes.
 *      UEquipmentDS::FindGrade(무기 등급)으로 MaxSockets를 구해 SetTempRuneCapacity(max(0, MaxSockets - 낀 영구 룬 수)).
 *   3) 방어구: 유효하면 UArmorDefinitionDA::Resolve → FindGradeEffect(등급) → GrantedEffects를 주인 ASC에 레벨 = 방어구 등급 번호(일반 1 ~ 전설 5, CT 열)로 적용(핸들 기억, Instant GE는 한 번 실행),
 *      GrantedTags를 루스 태그로, UInventoryComp::SetSlotBonus(Backpack, SafePouch).
 *   4) Weapon·Armor 저장 → OnEquipmentChanged.
 * - EndPlay: 방어구 효과를 뗀다.
 * - 로그는 LogRA에 "[Equipment]" 접두사.
 */
UCLASS(ClassGroup = (RA), meta = (BlueprintSpawnableComponent))
class RA_API UEquipmentComp : public UActorComponent
{
	GENERATED_BODY()

public:
	UEquipmentComp();

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void ApplyLoadout(const FWeaponInstance& InWeapon, const FArmorInstance& InArmor);

	UFUNCTION(BlueprintPure, Category = "Equipment")
	const FWeaponInstance& GetWeapon() const { return Weapon; }

	UFUNCTION(BlueprintPure, Category = "Equipment")
	const FArmorInstance& GetArmor() const { return Armor; }

	/** 장착 무기 등급의 총 소켓 수. 무기 인스턴스가 없으면 -1(제한 없음) */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	int32 GetMaxSockets() const;

	UPROPERTY(BlueprintAssignable, Category = "Equipment")
	FEquipmentChangedSignature OnEquipmentChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 출정 없이 바로 Play한 테스트 레벨에서도 무기 인스턴스를 쓸지 */
	UPROPERTY(EditDefaultsOnly, Category = "Equipment|Test")
	bool bApplyTestLoadout = false;

	UPROPERTY(EditDefaultsOnly, Category = "Equipment|Test", meta = (EditCondition = "bApplyTestLoadout"))
	FWeaponInstance TestWeapon;

	UPROPERTY(EditDefaultsOnly, Category = "Equipment|Test", meta = (EditCondition = "bApplyTestLoadout"))
	FArmorInstance TestArmor;

private:
	void RemoveArmorEffects();

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Equipment")
	FWeaponInstance Weapon;

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Equipment")
	FArmorInstance Armor;

	TArray<FActiveGameplayEffectHandle> ArmorEffectHandles;
	FGameplayTagContainer ArmorGrantedTags;
};
