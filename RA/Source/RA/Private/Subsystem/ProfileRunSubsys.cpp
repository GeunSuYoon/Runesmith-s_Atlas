#include "Subsystem/ProfileRunSubsys.h"
#include "Subsystem/ObjectPoolSubsys.h"
#include "Framework/RAProfiling.h"

#include "AbilitySystemComponent.h"
#include "Data/DungeonDefinitionDA.h"
#include "Data/ExpeditionDS.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Enemy/EnemyChar.h"
#include "EngineUtils.h"
#include "GAS/RAGameplayTags.h"
#include "GAS/StatAttrSet.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"

DEFINE_LOG_CATEGORY_STATIC(LogProfileRun, Log, All);

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorld GProfileRunCommand(
	TEXT("RA.ProfileRun"),
	TEXT("RA.ProfileRun — 입력 없이 정해진 순서(출정·전투·층 이동·보스 연출·귀환)를 돌리며 프레임을 측정하고 끝나면 게임을 끈다(개발용)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UProfileRunSubsys* Subsys = GameInstance ? GameInstance->GetSubsystem<UProfileRunSubsys>() : nullptr;
		if (!Subsys || !Subsys->StartProfileRun())
		{
			UE_LOG(LogProfileRun, Warning, TEXT("RA.ProfileRun: 시작하지 못했습니다(이미 진행 중이거나 게임 인스턴스 없음)."));
		}
	}));
#endif

bool UProfileRunSubsys::StartProfileRun()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	if (StepIndex != INDEX_NONE)
	{
		return false;
	}

	Steps.Reset();
	AddStep(0.f, TEXT("Start"), [] {});
	AddStep(6.f, TEXT("Depart"), [this]
	{
		const TArray<TSoftObjectPtr<UDungeonDefinitionDA>>& Dungeons = GetDefault<UExpeditionDS>()->ExpeditionDungeons;
		UExpeditionSubsys* Expedition = GetGameInstance()->GetSubsystem<UExpeditionSubsys>();
		UDungeonDefinitionDA* Dungeon = Dungeons.IsEmpty() ? nullptr : Dungeons[0].LoadSynchronous();
		if (!Expedition || !Dungeon || !Expedition->StartNewExpedition(Dungeon))
		{
			UE_LOG(LogProfileRun, Error, TEXT("출정 실패 — 저장 상태(정산 대기 등)를 확인하세요."));
		}
	});
	AddStep(7.f, TEXT("DungeonIdle"), [this] { MakePlayerInvincible(); });
	AddStep(4.f, TEXT("LightsOff"), [this] { ExecCommand(TEXT("ShowFlag.PointLights 0")); });
	AddStep(5.f, TEXT("LightsOn"), [this] { ExecCommand(TEXT("ShowFlag.PointLights 1")); });
	for (int32 Index = 1; Index <= 3; ++Index)
	{
		AddStep(5.f, FString::Printf(TEXT("Combat%d"), Index), [this] { MoveToNextCombatCell(); });
		AddStep(5.f, FString::Printf(TEXT("Kill%d"), Index), [this] { KillAllEnemies(); });
	}
	// 층에 도착한 칸(올라가면 계단 칸)에 적이 있으면 전투 잠금이 걸리므로, 옮기기 1초 전에 모두 처치한다.
	for (const int32 Floor : { 2, 1, 2, 1, 3 })
	{
		AddStep(3.f, FString::Printf(TEXT("ClearBeforeFloor%d"), Floor), [this] { KillAllEnemies(); });
		AddStep(1.f, FString::Printf(TEXT("Floor%d"), Floor), [this, Floor] { ExecCommand(FString::Printf(TEXT("RA.GoFloor %d"), Floor)); });
	}
	AddStep(4.f, TEXT("BossCell"), [this] { MakePlayerInvincible(); MoveToNextCombatCell(); });
	AddStep(5.f, TEXT("BossHalf"), [this] { SetBossHealthRatio(0.45f); });
	AddStep(8.f, TEXT("BossKill"), [this] { KillAllEnemies(); });
	AddStep(3.f, TEXT("KillRest"), [this] { KillAllEnemies(); });
	AddStep(3.f, TEXT("Return"), [this]
	{
		UExpeditionSubsys* Expedition = GetGameInstance()->GetSubsystem<UExpeditionSubsys>();
		if (!Expedition || !Expedition->FinishExpedition(GetPlayerPawn(), true))
		{
			UE_LOG(LogProfileRun, Error, TEXT("귀환 실패"));
		}
	});
	AddStep(8.f, TEXT("TownIdleEnd"), [this] { ExecCommand(TEXT("csvprofile stop")); });
	AddStep(5.f, TEXT("Quit"), [] { FPlatformMisc::RequestExit(false, TEXT("RA.ProfileRun")); });

	StepIndex = 0;
	StepTime = 0.f;
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UProfileRunSubsys::TickRun));
	UE_LOG(LogProfileRun, Log, TEXT("자동 측정 시작: 단계 %d개"), Steps.Num());
	return true;
#endif
}

void UProfileRunSubsys::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
	Super::Deinitialize();
}

void UProfileRunSubsys::AddStep(float Delay, const FString& Name, TFunction<void()> Action)
{
	Steps.Add({ Delay, Name, MoveTemp(Action) });
}

bool UProfileRunSubsys::TickRun(float DeltaTime)
{
	if (!Steps.IsValidIndex(StepIndex))
	{
		StepIndex = INDEX_NONE;
		return false;
	}

	StepTime += DeltaTime;
	FStep& Step = Steps[StepIndex];
	if (StepTime < Step.Delay)
	{
		return true;
	}

	StepTime = 0.f;
	++StepIndex;
	RA_PROFILE_MARK(TEXT("PR %s"), *Step.Name);
	UE_LOG(LogProfileRun, Log, TEXT("단계: %s"), *Step.Name);
	Step.Action();
	return true;
}

UWorld* UProfileRunSubsys::GetCurrentWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

APawn* UProfileRunSubsys::GetPlayerPawn() const
{
	UWorld* World = GetCurrentWorld();
	return World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
}

void UProfileRunSubsys::ExecCommand(const FString& Command) const
{
	if (GEngine)
	{
		GEngine->Exec(GetCurrentWorld(), *Command);
	}
}

void UProfileRunSubsys::MakePlayerInvincible() const
{
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPlayerPawn()))
	{
		if (!ASC->HasMatchingGameplayTag(RATags::State_Invincible))
		{
			ASC->AddLooseGameplayTag(RATags::State_Invincible);
		}
	}
}

void UProfileRunSubsys::MoveToNextCombatCell() const
{
	UWorld* World = GetCurrentWorld();
	UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
	FIntPoint Coord;
	if (Dungeon && Dungeon->GetNextPendingCombatCell(Coord))
	{
		Dungeon->MovePlayerToCell(Coord);
		UE_LOG(LogProfileRun, Log, TEXT("전투 칸 (%d,%d)로 이동"), Coord.X, Coord.Y);
	}
	else
	{
		UE_LOG(LogProfileRun, Warning, TEXT("적이 대기 중인 칸이 없습니다."));
	}
}

void UProfileRunSubsys::KillAllEnemies() const
{
	UWorld* World = GetCurrentWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AEnemyChar> It(World); It; ++It)
	{
		UAbilitySystemComponent* ASC = It->GetAbilitySystemComponent();
		if (ASC && !It->IsDead() && !UObjectPoolSubsys::IsPooledActor(*It))
		{
			ASC->SetNumericAttributeBase(UStatAttrSet::GetHealthAttribute(), 0.f);
		}
	}
}

void UProfileRunSubsys::SetBossHealthRatio(float Ratio) const
{
	UWorld* World = GetCurrentWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AEnemyChar> It(World); It; ++It)
	{
		UAbilitySystemComponent* ASC = It->GetAbilitySystemComponent();
		if (ASC && It->IsBoss() && !It->IsDead() && !UObjectPoolSubsys::IsPooledActor(*It))
		{
			const float MaxHealth = ASC->GetNumericAttribute(UStatAttrSet::GetMaxHealthAttribute());
			ASC->SetNumericAttributeBase(UStatAttrSet::GetHealthAttribute(), MaxHealth * Ratio);
		}
	}
}
