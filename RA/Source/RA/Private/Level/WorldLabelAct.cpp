#include "Level/WorldLabelAct.h"

#include "Components/WidgetComponent.h"
#include "Widget/WorldLabelWdgt.h"

AWorldLabelAct::AWorldLabelAct()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	LabelWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidget"));
	LabelWidget->SetupAttachment(Root);
	LabelWidget->SetWidgetSpace(EWidgetSpace::Screen);
	LabelWidget->SetDrawAtDesiredSize(true);
	LabelWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWorldLabelAct::BeginPlay()
{
	Super::BeginPlay();
	if (UWorldLabelWdgt* LabelObject = Cast<UWorldLabelWdgt>(LabelWidget->GetUserWidgetObject()))
	{
		LabelObject->SetLabel(Label);
	}
}
