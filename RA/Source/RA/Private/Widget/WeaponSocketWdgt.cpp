#include "Widget/WeaponSocketWdgt.h"

#include "Character/CombatChar.h"
#include "Component/EquipmentComp.h"
#include "Component/RuneCombatComp.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/EquipmentDS.h"
#include "Data/WeaponDefinitionDA.h"
#include "Widget/RuneSocketSlotWdgt.h"

void UWeaponSocketWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	APawn* Pawn = GetOwningPlayerPawn();
	EquipmentComp = Pawn ? Pawn->FindComponentByClass<UEquipmentComp>() : nullptr;
	RuneCombatComp = Pawn ? Pawn->FindComponentByClass<URuneCombatComp>() : nullptr;
	if (UEquipmentComp* Equipment = EquipmentComp.Get())
	{
		Equipment->OnEquipmentChanged.AddUniqueDynamic(this, &UWeaponSocketWdgt::HandleChanged);
	}
	if (URuneCombatComp* RuneCombat = RuneCombatComp.Get())
	{
		RuneCombat->OnRuneStacksChanged.AddUniqueDynamic(this, &UWeaponSocketWdgt::HandleChanged);
	}
	Refresh();
}

void UWeaponSocketWdgt::NativeDestruct()
{
	if (UEquipmentComp* Equipment = EquipmentComp.Get())
	{
		Equipment->OnEquipmentChanged.RemoveDynamic(this, &UWeaponSocketWdgt::HandleChanged);
	}
	if (URuneCombatComp* RuneCombat = RuneCombatComp.Get())
	{
		RuneCombat->OnRuneStacksChanged.RemoveDynamic(this, &UWeaponSocketWdgt::HandleChanged);
	}
	EquipmentComp.Reset();
	RuneCombatComp.Reset();
	Super::NativeDestruct();
}

void UWeaponSocketWdgt::Refresh()
{
	const APawn* Pawn = GetOwningPlayerPawn();
	const ACombatChar* CombatChar = Cast<ACombatChar>(Pawn);
	const UWeaponDefinitionDA* WeaponDefinition = CombatChar ? CombatChar->GetEquippedWeapon() : nullptr;
	if (WeaponNameValue)
	{
		WeaponNameValue->SetText(WeaponDefinition ? WeaponDefinition->DisplayName : FText::GetEmpty());
	}

	const UEquipmentComp* Equipment = EquipmentComp.Get();
	const FWeaponInstance* Weapon = Equipment ? &Equipment->GetWeapon() : nullptr;
	if (GradeValue)
	{
		FEquipmentGradeRow Grade;
		const bool bHasWeapon = Weapon && Weapon->IsValid();
		if (bHasWeapon)
		{
			UEquipmentDS::FindGrade(Weapon->Grade, Grade);
		}
		GradeValue->SetText(Grade.DisplayName);
		GradeValue->SetColorAndOpacity(Grade.Color);
		GradeValue->SetVisibility(bHasWeapon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!SocketContainer)
	{
		return;
	}

	const URuneCombatComp* RuneCombat = RuneCombatComp.Get();
	const TArray<URuneDefinitionDA*> BaseRunes = RuneCombat ? RuneCombat->GetBaseRunes() : TArray<URuneDefinitionDA*>();
	const TArray<URuneDefinitionDA*> TempRunes = RuneCombat ? RuneCombat->GetRunTempRunes() : TArray<URuneDefinitionDA*>();
	const int32 MaxSockets = Equipment ? Equipment->GetMaxSockets() : INDEX_NONE;
	int32 SocketCount = MaxSockets < 0 ? BaseRunes.Num() + TempRunes.Num() : MaxSockets;
	if (!Pawn)
	{
		SocketCount = FMath::Max(PreviewSocketCount, 0);
	}

	while (SlotWidgets.Num() > SocketCount)
	{
		SlotWidgets.Last()->RemoveFromParent();
		SlotWidgets.Pop();
	}
	while (SlotWidgetClass && SlotWidgets.Num() < SocketCount)
	{
		URuneSocketSlotWdgt* SlotWidget = CreateWidget<URuneSocketSlotWdgt>(this, SlotWidgetClass);
		if (!SlotWidget || !SocketContainer->AddChild(SlotWidget))
		{
			break;
		}
		SlotWidgets.Add(SlotWidget);
	}

	for (int32 Index = 0; Index < SlotWidgets.Num(); ++Index)
	{
		URuneSocketSlotWdgt* SlotWidget = SlotWidgets[Index];
		const int32 TempIndex = Index - BaseRunes.Num();
		if (BaseRunes.IsValidIndex(Index))
		{
			SlotWidget->SetSocket(Index, ERuneSocketState::Permanent, BaseRunes[Index]);
		}
		else if (TempRunes.IsValidIndex(TempIndex))
		{
			SlotWidget->SetSocket(Index, ERuneSocketState::Temporary, TempRunes[TempIndex]);
		}
		else
		{
			SlotWidget->SetSocket(Index, ERuneSocketState::Empty, nullptr);
		}
		SlotWidget->SetClickable(false);
		SlotWidget->SetSelected(false);
	}
}

void UWeaponSocketWdgt::HandleChanged()
{
	Refresh();
}
