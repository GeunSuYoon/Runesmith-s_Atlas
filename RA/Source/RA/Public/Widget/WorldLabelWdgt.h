#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WorldLabelWdgt.generated.h"

class UTextBlock;

/**
 * 월드 물체 위에 화면 공간으로 뜨는 이름표 (M2-3, WBP_World_Label, 2026-11-30 사용자 요청: 맵 글자를 위젯처럼).
 * 액터의 UWidgetComponent(Space = Screen)가 이 계열 WBP를 띄우고, 액터가 SetLabel로 이름을 넣는다(거점 시설 = FacilityName).
 * UMG 글꼴을 쓰므로 한글이 깨지지 않는다(TextRenderActor는 엔진 기본 글꼴에 한글이 없다).
 */
UCLASS(Abstract)
class RA_API UWorldLabelWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "World Label")
	void SetLabel(const FText& Label);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;
};
