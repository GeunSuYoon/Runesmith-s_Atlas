#include "Subsystem/SaveSubsys.h"

#include "Data/ExpeditionDS.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Save/RASG.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/TownSubsys.h"

DEFINE_LOG_CATEGORY(LogSave);

namespace
{
	bool WriteSave(URASG* Save)
	{
		const UExpeditionDS* Settings = GetDefault<UExpeditionDS>();
		if (!UGameplayStatics::SaveGameToSlot(Save, Settings->SaveSlotName, Settings->SaveUserIndex))
		{
			UE_LOG(LogSave, Warning, TEXT("Failed to write save slot %s."), *Settings->SaveSlotName);
			return false;
		}

		UE_LOG(LogSave, Verbose, TEXT("Wrote save slot %s."), *Settings->SaveSlotName);
		return true;
	}

#if !UE_BUILD_SHIPPING
	USaveSubsys* GetSaveSubsystem(UWorld* World)
	{
		return UGameInstance::GetSubsystem<USaveSubsys>(World ? World->GetGameInstance() : nullptr);
	}

	FAutoConsoleCommandWithWorld SaveDeleteCommand(
		TEXT("RA.SaveDelete"),
		TEXT("Delete the save slot. The current game stays in memory."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (USaveSubsys* Save = GetSaveSubsystem(World))
			{
				Save->DeleteSave();
			}
		}));

	FAutoConsoleCommandWithWorld SaveNowCommand(
		TEXT("RA.SaveNow"),
		TEXT("Save the current town state immediately."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (USaveSubsys* Save = GetSaveSubsystem(World))
			{
				Save->SaveNow();
			}
		}));
#endif
}

void USaveSubsys::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UTownSubsys>();
	Super::Initialize(Collection);

	if (!IsSaveEnabled())
	{
		UE_LOG(LogSave, Log, TEXT("Saving is disabled in the editor."));
		return;
	}

	UExpeditionSubsys* Expedition = GetExpedition();
	if (!Expedition)
	{
		return;
	}

	const UExpeditionDS* Settings = GetDefault<UExpeditionDS>();
	if (UGameplayStatics::DoesSaveGameExist(Settings->SaveSlotName, Settings->SaveUserIndex))
	{
		const URASG* Save = Cast<URASG>(UGameplayStatics::LoadGameFromSlot(Settings->SaveSlotName, Settings->SaveUserIndex));
		if (Save && Save->SaveVersion <= URASG::CurrentVersion && Expedition->RestoreSavedState(Save->TownState, Save->PendingResult))
		{
			UE_LOG(LogSave, Log, TEXT("Loaded save slot %s."), *Settings->SaveSlotName);
		}
		else
		{
			UE_LOG(LogSave, Warning, TEXT("Could not restore save slot %s. Using new game state until the next save."),
				*Settings->SaveSlotName);
		}
	}
	else
	{
		SaveNow();
	}

	Expedition->OnTownStateChanged.AddUniqueDynamic(this, &USaveSubsys::HandleTownStateChanged);
}

void USaveSubsys::Deinitialize()
{
	if (UExpeditionSubsys* Expedition = GetExpedition())
	{
		Expedition->OnTownStateChanged.RemoveDynamic(this, &USaveSubsys::HandleTownStateChanged);
	}
	if (SaveTickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(SaveTickerHandle);
	}
	if (PendingSave)
	{
		WritePendingSave(0.f);
	}
	Super::Deinitialize();
}

bool USaveSubsys::IsSaveEnabled() const
{
	return !GIsEditor || GetDefault<UExpeditionDS>()->bUseSaveInEditor;
}

bool USaveSubsys::SaveNow()
{
	const UExpeditionSubsys* Expedition = GetExpedition();
	if (!IsSaveEnabled() || !Expedition || Expedition->IsExpeditionActive())
	{
		return false;
	}

	CapturePendingSave();
	const bool bSaved = WriteSave(PendingSave);
	if (bSaved)
	{
		FTSTicker::RemoveTicker(SaveTickerHandle);
		SaveTickerHandle.Reset();
		PendingSave = nullptr;
	}
	return bSaved;
}

bool USaveSubsys::DeleteSave()
{
	if (!IsSaveEnabled())
	{
		return false;
	}

	const UExpeditionDS* Settings = GetDefault<UExpeditionDS>();
	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(Settings->SaveSlotName, Settings->SaveUserIndex);
	if (!bDeleted && UGameplayStatics::DoesSaveGameExist(Settings->SaveSlotName, Settings->SaveUserIndex))
	{
		UE_LOG(LogSave, Warning, TEXT("Failed to delete save slot %s."), *Settings->SaveSlotName);
		return false;
	}

	// A queued snapshot must not recreate a deleted slot on the next tick or at shutdown.
	FTSTicker::RemoveTicker(SaveTickerHandle);
	SaveTickerHandle.Reset();
	PendingSave = nullptr;
	return bDeleted;
}

void USaveSubsys::HandleTownStateChanged()
{
	const UExpeditionSubsys* Expedition = GetExpedition();
	if (!IsSaveEnabled() || !Expedition || Expedition->IsExpeditionActive())
	{
		return;
	}

	CapturePendingSave();
	if (!SaveTickerHandle.IsValid())
	{
		SaveTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &USaveSubsys::WritePendingSave));
	}
}

bool USaveSubsys::WritePendingSave(float DeltaTime)
{
	SaveTickerHandle.Reset();
	if (PendingSave)
	{
		WriteSave(PendingSave);
		PendingSave = nullptr;
	}
	return false;
}

void USaveSubsys::CapturePendingSave()
{
	const UExpeditionSubsys* Expedition = GetExpedition();
	if (!Expedition)
	{
		return;
	}

	if (!PendingSave)
	{
		PendingSave = NewObject<URASG>(this);
	}
	PendingSave->TownState = Expedition->GetTownState();
	PendingSave->PendingResult = Expedition->GetPendingResult();
}

UExpeditionSubsys* USaveSubsys::GetExpedition() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
}
