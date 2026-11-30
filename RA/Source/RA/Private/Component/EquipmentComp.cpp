#include "Component/EquipmentComp.h"

#include "AbilitySystemComponent.h"
#include "Component/InventoryComp.h"
#include "Component/RuneCombatComp.h"
#include "Data/ArmorDefinitionDA.h"
#include "Data/EquipmentDS.h"
#include "Data/RuneDefinitionDA.h"
#include "Data/WeaponDefinitionDA.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Player/PlayerChar.h"
#include "RA.h"
#include "Subsystem/ExpeditionSubsys.h"

UEquipmentComp::UEquipmentComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEquipmentComp::BeginPlay()
{
	Super::BeginPlay();

	const UGameInstance* Game = GetWorld()->GetGameInstance();
	const UExpeditionSubsys* Expedition = Game ? Game->GetSubsystem<UExpeditionSubsys>() : nullptr;
	if (Expedition && Expedition->IsExpeditionActive())
	{
		const FExpeditionLaunch& Launch = Expedition->GetActiveLaunch();
		ApplyLoadout(Launch.Weapon, Launch.Armor);
	}
	else if (bApplyTestLoadout)
	{
		ApplyLoadout(TestWeapon, TestArmor);
	}
}

void UEquipmentComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveArmorEffects();
	Super::EndPlay(EndPlayReason);
}

void UEquipmentComp::ApplyLoadout(const FWeaponInstance& InWeapon, const FArmorInstance& InArmor)
{
	APlayerChar* Player = Cast<APlayerChar>(GetOwner());
	if (!Player)
	{
		return;
	}

	RemoveArmorEffects();

	if (InWeapon.IsValid())
	{
		const UAssetManager& AssetManager = UAssetManager::Get();
		const FSoftObjectPath WeaponPath = AssetManager.GetPrimaryAssetPath(InWeapon.Weapon);
		if (UWeaponDefinitionDA* Definition = WeaponPath.IsValid() ? Cast<UWeaponDefinitionDA>(WeaponPath.TryLoad()) : nullptr)
		{
			Player->SetEquippedWeapon(Definition);
		}
		else
		{
			UE_LOG(LogRA, Warning, TEXT("[Equipment] Missing weapon definition: %s"), *InWeapon.Weapon.ToString());
		}

		if (URuneCombatComp* RuneCombat = Player->GetRuneCombatComp())
		{
			TArray<URuneDefinitionDA*> BaseRunes;
			for (const FPrimaryAssetId& RuneId : InWeapon.PermanentRunes)
			{
				if (!RuneId.IsValid())
				{
					continue;
				}

				const FSoftObjectPath RunePath = AssetManager.GetPrimaryAssetPath(RuneId);
				if (URuneDefinitionDA* Rune = RunePath.IsValid() ? Cast<URuneDefinitionDA>(RunePath.TryLoad()) : nullptr)
				{
					BaseRunes.Add(Rune);
				}
				else
				{
					UE_LOG(LogRA, Warning, TEXT("[Equipment] Missing rune definition: %s"), *RuneId.ToString());
				}
			}

			FEquipmentGradeRow Grade;
			UEquipmentDS::FindGrade(InWeapon.Grade, Grade);
			const int32 TempCapacity = FMath::Max(0, FMath::Max(0, Grade.MaxSockets) - BaseRunes.Num());
			RuneCombat->SetBaseRunes(BaseRunes);
			RuneCombat->SetTempRuneCapacity(TempCapacity);
			UE_LOG(LogRA, Log, TEXT("[Equipment] Weapon=%s MaxSockets=%d BaseRunes=%d TempSocketCapacity=%d"),
				*InWeapon.Weapon.ToString(), Grade.MaxSockets, BaseRunes.Num(), TempCapacity);
		}
	}

	if (const UArmorDefinitionDA* Definition = UArmorDefinitionDA::Resolve(InArmor.Armor))
	{
		if (const FArmorGradeEffect* GradeEffect = Definition->FindGradeEffect(InArmor.Grade))
		{
			if (UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent())
			{
				FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
				Context.AddSourceObject(Definition);
				// 레벨 = 등급 번호(일반 1 ~ 전설 5). GE 수치는 CurveTable의 그 열에서 읽는다.
				const float ArmorLevel = static_cast<float>(static_cast<int32>(InArmor.Grade) + 1);
				for (const TSubclassOf<UGameplayEffect>& Effect : GradeEffect->GrantedEffects)
				{
					if (!Effect)
					{
						continue;
					}

					const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(Effect, ArmorLevel, Context);
					if (Spec.IsValid())
					{
						const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
						if (Handle.IsValid())
						{
							ArmorEffectHandles.Add(Handle);
						}
					}
				}
				ArmorGrantedTags = GradeEffect->GrantedTags;
				ASC->AddLooseGameplayTags(ArmorGrantedTags);
			}
			if (UInventoryComp* Inventory = Player->GetInventoryComp())
			{
				Inventory->SetSlotBonus(GradeEffect->BackpackSlotBonus, GradeEffect->SafePouchSlotBonus);
			}

			UE_LOG(LogRA, Log, TEXT("[Equipment] Armor=%s Effects=%d BackpackBonus=%d SafePouchBonus=%d"),
				*InArmor.Armor.ToString(), ArmorEffectHandles.Num(), GradeEffect->BackpackSlotBonus, GradeEffect->SafePouchSlotBonus);
		}
		else
		{
			UE_LOG(LogRA, Warning, TEXT("[Equipment] No matching grade effect for %s"), *InArmor.Armor.ToString());
		}
	}

	Weapon = InWeapon;
	Armor = InArmor;
	OnEquipmentChanged.Broadcast();
}

int32 UEquipmentComp::GetMaxSockets() const
{
	if (!Weapon.IsValid())
	{
		return -1;
	}

	FEquipmentGradeRow Grade;
	UEquipmentDS::FindGrade(Weapon.Grade, Grade);
	return FMath::Max(0, Grade.MaxSockets);
}

void UEquipmentComp::RemoveArmorEffects()
{
	if (APlayerChar* Player = Cast<APlayerChar>(GetOwner()))
	{
		if (UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent())
		{
			for (const FActiveGameplayEffectHandle& Handle : ArmorEffectHandles)
			{
				ASC->RemoveActiveGameplayEffect(Handle, 1);
			}
			ASC->RemoveLooseGameplayTags(ArmorGrantedTags);
		}
		if (UInventoryComp* Inventory = Player->GetInventoryComp())
		{
			Inventory->SetSlotBonus(0, 0);
		}
	}

	ArmorEffectHandles.Reset();
	ArmorGrantedTags.Reset();
}
