#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "ComboEventAN.generated.h"

/**
 * 몽타주의 특정 시점에 소유 캐릭터에게 GameplayEvent를 보낸다.
 * 콤보 몽타주에는 타마다 두 개를 배치한다.
 * - EventTag = Event.Combo.Hit  : 히트 판정 시점
 * - EventTag = Event.Combo.Next : 예약된 다음 타로 넘어가는 시점 (입력 유예가 끝나는 시점)
 */
UCLASS(meta = (DisplayName = "Combo Event"))
class RA_API UComboEventAN : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	UPROPERTY(EditAnywhere, Category = "Combo", meta = (Categories = "Event.Combo"))
	FGameplayTag EventTag;
};
