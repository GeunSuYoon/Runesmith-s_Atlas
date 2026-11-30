#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TownFacilityWdgt.generated.h"

class ATownFacilityAct;
class UButton;
class UExpeditionSubsys;
class UPrimaryDataAsset;
class UTextBlock;
class UTownSubsys;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTownFacilityCloseRequested, class UTownFacilityWdgt*);

/**
 * 거점 시설 화면 기반 (M2-3). ATownFacilityAct::ScreenClass가 이 계열 WBP를 가리키고, ARAPC::OpenFacilityScreen이 띄운다.
 * 파생: UTownStorageWdgt(창고 5탭), UTownForgeWdgt(대장간), UTownShopWdgt(상점), UTownDepartWdgt(출정).
 *
 * 동작 계약 (Claude 구현)
 * - SetFacility(시설): 시설을 기억하고 TitleText(있으면) = 시설 이름 → OnFacilitySet() → RefreshFacility().
 * - NativeConstruct: CloseButton(있으면) → RequestClose. UExpeditionSubsys::OnTownStateChanged 구독 → RefreshFacility.
 * - NativeDestruct: 구독 해제.
 * - RequestClose: OnCloseRequested(this) — ARAPC가 받아 화면을 내린다.
 * 파생 클래스는 OnFacilitySet(데이터 캐스트 등)과 RefreshFacility(값 채우기)만 덮어쓴다. 라벨은 WBP에 적는다.
 */
UCLASS(Abstract)
class RA_API UTownFacilityWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetFacility(ATownFacilityAct* InFacility);

	UFUNCTION(BlueprintPure, Category = "Town Facility")
	ATownFacilityAct* GetFacility() const { return Facility.Get(); }

	/** 시설의 FacilityData (없으면 nullptr) */
	UFUNCTION(BlueprintPure, Category = "Town Facility")
	UPrimaryDataAsset* GetFacilityData() const;

	/** 닫기 요청 (닫기 버튼·Esc). 실제로 내리는 것은 ARAPC */
	UFUNCTION(BlueprintCallable, Category = "Town Facility")
	void RequestClose();

	/** 상태로 화면을 다시 채운다. 파생 클래스가 덮어쓴다 */
	virtual void RefreshFacility() {}

	FOnTownFacilityCloseRequested OnCloseRequested;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** SetFacility 직후, 첫 RefreshFacility 전에 한 번 */
	virtual void OnFacilitySet() {}

	UExpeditionSubsys* GetExpeditionSubsys() const;
	UTownSubsys* GetTownSubsys() const;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

private:
	UFUNCTION()
	void HandleTownStateChanged();

	UFUNCTION()
	void HandleCloseClicked();

	TWeakObjectPtr<ATownFacilityAct> Facility;
};
