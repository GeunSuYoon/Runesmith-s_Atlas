#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractIntf.h"
#include "TownFacilityAct.generated.h"

class UPrimaryDataAsset;
class USphereComponent;
class UWidgetComponent;
class UStaticMeshComponent;
class UTownFacilityWdgt;

/**
 * 거점 맵의 시설(NPC·물건) 하나 (M2-3, 2026-11-30 사용자 결정: 거점은 걸어 다니는 레벨이고 시설과 상호작용해 화면을 연다).
 * 창고·대장간·상점·출정 게시판 모두 이 클래스를 상속한 BP(BP_TownFacilityAct_<시설>)이고, 차이는 데이터뿐이다:
 * - ScreenClass: E를 누르면 여는 화면(UTownFacilityWdgt 계열 WBP)
 * - FacilityData: 화면에 넘길 데이터(상점이면 UShopDefinitionDA). 비워도 된다.
 * 코드에 시설 이름이 없다. 새 시설(다른 상점 등)은 BP와 데이터만 더한다.
 *
 * 흐름: InteractSphere 안에서 E → ARAPC::OnInteract → Interact → 폰의 컨트롤러(ARAPC)::OpenFacilityScreen(this)
 *       → ScreenClass 위젯 생성 → UTownFacilityWdgt::SetFacility(this) → 화면 표시. 닫기(Esc·닫기 버튼) → ARAPC::CloseFacilityScreen.
 * 기본 모습은 엔진 원기둥(충돌 있음). 메시·색은 BP에서 바꾼다.
 */
UCLASS(Blueprintable)
class RA_API ATownFacilityAct : public AActor, public IInteractIntf
{
	GENERATED_BODY()

public:
	ATownFacilityAct();

	UFUNCTION(BlueprintPure, Category = "Town Facility")
	TSubclassOf<UTownFacilityWdgt> GetScreenClass() const { return ScreenClass; }

	UFUNCTION(BlueprintPure, Category = "Town Facility")
	UPrimaryDataAsset* GetFacilityData() const { return FacilityData; }

	UFUNCTION(BlueprintPure, Category = "Town Facility")
	const FText& GetFacilityName() const { return FacilityName; }

	// IInteractIntf
	/** 살아 있는 폰이고 ScreenClass가 있으면 true */
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	/** 폰의 컨트롤러가 ARAPC면 OpenFacilityScreen(this), 열렸으면 OnFacilityOpened */
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const override;

protected:
	virtual void BeginPlay() override;

	/** 화면이 열린 직후 (BP 연출: NPC 인사 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Town Facility")
	void OnFacilityOpened(APawn* InstigatorPawn);

	/** 시설 이름 (화면 제목. 화면 WBP가 GetFacilityName으로 읽는다) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Facility")
	FText FacilityName;

	/** E로 여는 화면 (WBP_Town_Storage / Forge / Shop / Depart 등) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Facility")
	TSubclassOf<UTownFacilityWdgt> ScreenClass;

	/** 화면에 넘길 데이터 (상점: DA_Shop_<이름>). 화면이 필요한 타입으로 캐스트한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Facility")
	TObjectPtr<UPrimaryDataAsset> FacilityData;

private:
	UPROPERTY(VisibleAnywhere, Category = "Town Facility")
	TObjectPtr<USceneComponent> Root;

	/** 모습 (임시: 엔진 원기둥, 폰을 막는다) */
	UPROPERTY(VisibleAnywhere, Category = "Town Facility")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 사용 범위. 플레이어 캡슐이 이 구와 겹치면 E로 연다 */
	UPROPERTY(VisibleAnywhere, Category = "Town Facility")
	TObjectPtr<USphereComponent> InteractSphere;

	/**
	 * 머리 위 이름표 (화면 공간, 2026-11-30 사용자 요청). 위젯 클래스는 BP 컴포넌트에서 WBP_World_Label(UWorldLabelWdgt)로 지정한다.
	 * BeginPlay에서 위젯이 UWorldLabelWdgt면 SetLabel(FacilityName).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Town Facility", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> NameplateWidget;
};
