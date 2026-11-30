#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractIntf.generated.h"

class APawn;

UINTERFACE(MinimalAPI, BlueprintType)
class UInteractIntf : public UInterface
{
	GENERATED_BODY()
};

/**
 * 조사 키(E)로 상호작용하는 액터. (표식, 이후 룬 성소·발견물 등)
 * ARAPC가 E 입력을 받으면 폰과 겹친 액터 중 이 인터페이스를 구현하고 CanInteract가 true인 가장 가까운 것 하나에 Interact를 부른다.
 * 상호작용 범위는 각 액터의 충돌(겹침) 영역으로 정한다. 폰의 캡슐과 겹쳐야 후보가 된다.
 */
class RA_API IInteractIntf
{
	GENERATED_BODY()

public:
	/** 지금 상호작용할 수 있는지. false면 후보에서 빠진다. (예: 이미 조사한 표식) */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interact")
	bool CanInteract(APawn* InstigatorPawn) const;

	/** 상호작용을 실행한다. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interact")
	void Interact(APawn* InstigatorPawn);

	/**
	 * 상호작용 안내에 보일 이름 (M2-3, 2026-11-30 사용자 요청: 가까이 가면 상호작용 위젯). 예: "상점", "벌레 껍질 ×2".
	 * ARAPC가 지금 E로 상호작용할 대상의 이 값을 UInteractPromptWdgt에 넘긴다. 비어 있으면 위젯의 기본 문구를 쓴다.
	 * 문구는 각 액터의 데이터(시설 이름·아이템 이름·표식 행 이름) 또는 EditDefaultsOnly FText에서 가져온다.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interact")
	FText GetInteractLabel(APawn* InstigatorPawn) const;
	virtual FText GetInteractLabel_Implementation(APawn* InstigatorPawn) const { return FText::GetEmpty(); }
};
