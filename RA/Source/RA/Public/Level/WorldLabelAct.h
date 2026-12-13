#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldLabelAct.generated.h"

class UWidgetComponent;

/**
 * 맵에 세우는 글자 하나 (2026-12-13, 거점 꾸미기: 훈련장 이름표).
 * 화면 공간 UWidgetComponent가 UWorldLabelWdgt 계열 WBP(WBP_World_Label)를 띄우고, BeginPlay에 Label을 넣는다.
 * TextRenderActor는 엔진 기본 글꼴에 한글이 없어 쓰지 않는다(Architecture.md "상호작용 안내와 월드 이름표").
 * 글자는 레벨 인스턴스의 Label에서 바꾸고, 위젯 클래스는 LabelWidget의 Widget Class에서 정한다.
 */
UCLASS()
class RA_API AWorldLabelAct : public AActor
{
	GENERATED_BODY()

public:
	AWorldLabelAct();

protected:
	virtual void BeginPlay() override;

	/** 띄울 글자 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Label")
	FText Label;

	UPROPERTY(VisibleAnywhere, Category = "World Label")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "World Label", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> LabelWidget;
};
