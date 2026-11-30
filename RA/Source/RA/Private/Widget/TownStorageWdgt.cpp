#include "Widget/TownStorageWdgt.h"

#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"

// ---- 아래 본문은 T027 (Codex) ----

void UTownStorageWdgt::SelectTab(int32 TabIndex)
{
	UButton* const TabButtons[] = { WeaponTabButton, ArmorTabButton, RuneTabButton, ItemTabButton, MapTabButton };
	if (!TabSwitcher || TabIndex < 0 || TabIndex >= TabSwitcher->GetNumWidgets() || TabIndex >= UE_ARRAY_COUNT(TabButtons))
	{
		return;
	}

	TabSwitcher->SetActiveWidgetIndex(TabIndex);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(TabButtons); ++Index)
	{
		if (UButton* Button = TabButtons[Index])
		{
			Button->SetIsEnabled(Index != TabIndex);
		}
	}
}

void UTownStorageWdgt::NativeConstruct()
{
	Super::NativeConstruct();

	if (WeaponTabButton)
	{
		WeaponTabButton->OnClicked.AddUniqueDynamic(this, &UTownStorageWdgt::HandleWeaponTab);
	}
	if (ArmorTabButton)
	{
		ArmorTabButton->OnClicked.AddUniqueDynamic(this, &UTownStorageWdgt::HandleArmorTab);
	}
	if (RuneTabButton)
	{
		RuneTabButton->OnClicked.AddUniqueDynamic(this, &UTownStorageWdgt::HandleRuneTab);
	}
	if (ItemTabButton)
	{
		ItemTabButton->OnClicked.AddUniqueDynamic(this, &UTownStorageWdgt::HandleItemTab);
	}
	if (MapTabButton)
	{
		MapTabButton->OnClicked.AddUniqueDynamic(this, &UTownStorageWdgt::HandleMapTab);
	}
	SelectTab(InitialTab);
}

void UTownStorageWdgt::HandleWeaponTab()
{
	SelectTab(0);
}

void UTownStorageWdgt::HandleArmorTab()
{
	SelectTab(1);
}

void UTownStorageWdgt::HandleRuneTab()
{
	SelectTab(2);
}

void UTownStorageWdgt::HandleItemTab()
{
	SelectTab(3);
}

void UTownStorageWdgt::HandleMapTab()
{
	SelectTab(4);
}
