#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractPromptWdgt.generated.h"

class UTextBlock;

/**
 * 상호작용 안내 (M2-3, WBP_HUD_InteractPrompt, 2026-11-30 사용자 요청: 가까이 가면 상호작용 위젯).
 * ARAPC가 지금 E로 상호작용할 대상이 있으면 띄우고, 대상 위(InteractPromptOffset)를 화면에 투영한 자리에 둔다.
 * 거점 시설, 바닥 부산물, 룬 성소, 표식, 계단, 귀환 지점 등 IInteractIntf 대상 모두 같다.
 * - SetLabel(문구, 번호, 수): LabelText = 문구, 비어 있으면 DefaultLabel. 키 표시("E")는 WBP에 적는다.
 *   겹친 후보가 둘 이상이면(M3-4) CycleFormat("{Label}   ({Index}/{Count} · 휠)")으로 적는다.
 */
UCLASS(Abstract)
class RA_API UInteractPromptWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetLabel(const FText& Label, int32 Index = INDEX_NONE, int32 Count = 0);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(EditDefaultsOnly, Category = "Interact|Text")
	FText DefaultLabel = NSLOCTEXT("Interact", "Default", "상호작용");

	/** 후보가 둘 이상일 때 문구. {Label} = 대상 이름, {Index} = 고른 번호(1부터), {Count} = 후보 수 */
	UPROPERTY(EditDefaultsOnly, Category = "Interact|Text")
	FText CycleFormat = NSLOCTEXT("Interact", "Cycle", "{Label}   ({Index}/{Count} · 휠)");
};
