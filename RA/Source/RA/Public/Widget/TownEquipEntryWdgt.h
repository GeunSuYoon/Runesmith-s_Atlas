#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/EquipmentData.h"
#include "TownEquipEntryWdgt.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTownEquipEntrySelectedSignature, FGuid, InstanceId);

/**
 * 거점 장착 화면의 무기 또는 방어구 한 줄 (M2-2, WBP_Town_EquipEntry, 본문 T024).
 *
 * 동작 계약
 * - SetWeapon(무기, 장착 중, 선택됨) / SetArmor(방어구, 장착 중): 정의를 에셋 매니저로 찾아 NameText = DisplayName, Icon = 정의 Icon(없으면 숨김),
 *   GradeText = UEquipmentDS::FindGrade(등급).DisplayName(색 = 등급 Color). 무효 방어구(맨몸 항목)면 NameText = UnarmoredText, GradeText 숨김.
 *   EquippedMark는 장착 중일 때만, SelectedFrame은 선택됨일 때만 보인다. EquipButton은 장착 중이면 비활성.
 * - EquipButton → UExpeditionSubsys::EquipWeapon / EquipArmor(Id). SelectButton → OnEntrySelected(Id)(무기만 의미 있음: 소켓 편집 대상).
 */
UCLASS(abstract)
class RA_API UTownEquipEntryWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetWeapon(const FWeaponInstance& InWeapon, bool bEquipped, bool bSelected);
	void SetArmor(const FArmorInstance& InArmor, bool bEquipped);

	UPROPERTY(BlueprintAssignable, Category = "Town")
	FTownEquipEntrySelectedSignature OnEntrySelected;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SelectButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> EquipButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GradeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EquippedMark;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedFrame;

	/** 방어구를 벗는 항목의 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Town")
	FText UnarmoredText = NSLOCTEXT("TownEquip", "Unarmored", "방어구 없음");

private:
	UFUNCTION()
	void HandleSelectClicked();

	UFUNCTION()
	void HandleEquipClicked();

	FGuid InstanceId;
	bool bIsWeapon = true;
};
