#include "Level/DungeonGridAct.h"
#include "Framework/RAProfiling.h"

#include "Components/BillboardComponent.h"
#include "Data/DungeonDefinitionDA.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Subsystem/DungeonSubsys.h"
#include "Subsystem/ExpeditionSubsys.h"
#include "Subsystem/ObjectPoolSubsys.h"

namespace
{
	const FName PreviewTag(TEXT("DungeonPreview"));
}

ADungeonGridAct::ADungeonGridAct()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(GetRootComponent());
	}
#endif
}

void ADungeonGridAct::BeginPlay()
{
	RA_PROFILE_SCOPE(RA_DungeonGridBeginPlay);
	RA_PROFILE_MARK(TEXT("RA DungeonBeginPlay"));
	// 에디터 미리보기가 Play 월드로 복제됐을 경우를 대비해 먼저 지운다.
	DestroyPreviewActors();

	Super::BeginPlay();

	if (bBuildOnBeginPlay)
	{
		// 던전 정의의 풀 웜업을 프레임마다 나눠 끝낸 뒤 짓는다(로딩 화면이 그동안 덮는다).
		UObjectPoolSubsys* Pool = GetWorld() ? GetWorld()->GetSubsystem<UObjectPoolSubsys>() : nullptr;
		const UDungeonDefinitionDA* Definition = ResolveBuildDefinition();
		if (Pool && Definition && (!Definition->PoolWarmup.IsEmpty() || !Definition->PrewarmEffects.IsEmpty()))
		{
			Pool->WarmupAsync(Definition->PoolWarmup, Definition->PrewarmEffects, [WeakThis = TWeakObjectPtr<ADungeonGridAct>(this)]()
			{
				if (ADungeonGridAct* Self = WeakThis.Get())
				{
					Self->BuildDungeon();
				}
			});
		}
		else
		{
			BuildDungeon();
		}
	}
}

UDungeonDefinitionDA* ADungeonGridAct::ResolveBuildDefinition() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UExpeditionSubsys* Expedition = bUseExpeditionLaunch && GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	if (Expedition && Expedition->IsExpeditionActive())
	{
		if (UDungeonDefinitionDA* Definition = Expedition->GetActiveLaunch().Dungeon.LoadSynchronous())
		{
			return Definition;
		}
	}
	return Dungeon;
}

bool ADungeonGridAct::BuildDungeon()
{
	UDungeonSubsys* DungeonSubsys = GetWorld() ? GetWorld()->GetSubsystem<UDungeonSubsys>() : nullptr;
	if (!DungeonSubsys)
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UExpeditionSubsys* Expedition = bUseExpeditionLaunch && GameInstance ? GameInstance->GetSubsystem<UExpeditionSubsys>() : nullptr;
	const FTransform Origin = GetActorTransform();

	bool bBuilt;
	if (Expedition && Expedition->IsExpeditionActive())
	{
		const FExpeditionLaunch& Launch = Expedition->GetActiveLaunch();
		UDungeonDefinitionDA* Definition = Launch.Dungeon.LoadSynchronous();
		if (!Definition)
		{
			Definition = Dungeon;
		}

		bBuilt = Launch.CarriedMap.IsValid()
			? DungeonSubsys->BuildDungeonWithMap(Definition, Launch.CarriedMap.Record, 0, Origin)
			: DungeonSubsys->BuildDungeon(Definition, 0, 0, Origin);
	}
	else
	{
		bBuilt = DungeonSubsys->BuildDungeon(Dungeon, MapSeedOverride, RunSeed, Origin);
	}

	if (!bBuilt)
	{
		return false;
	}

	if (bMovePlayerToEntrance)
	{
		DungeonSubsys->MovePlayerToEntrance();
	}

	// 던전을 다 지은 뒤 거점 레벨을 미리 불러 둔다(귀환 로딩 단축)
	if (GameInstance)
	{
		if (UExpeditionSubsys* ExpeditionToPreload = GameInstance->GetSubsystem<UExpeditionSubsys>())
		{
			ExpeditionToPreload->PreloadTownLevel();
		}
	}
	return true;
}

// ============================================================================
// 에디터 미리보기
// ============================================================================

void ADungeonGridAct::PreviewDungeon()
{
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld())
	{
		return;
	}

	ClearPreview();
	if (!Dungeon)
	{
		PreviewInfo = TEXT("Dungeon(던전 정의)을 먼저 지정하세요.");
		return;
	}

	const int32 MapSeed = UDungeonSubsys::ResolveSeed(MapSeedOverride != 0 ? MapSeedOverride : Dungeon->MapSeed);
	FDungeonLayout Layout;
	if (!UDungeonSubsys::GenerateLayout(*Dungeon, MapSeed, PreviewFloor, Layout))
	{
		PreviewInfo = TEXT("지형 생성 실패 (GridPresetTable 확인)");
		return;
	}

	FTransform Origin = GetActorTransform();
	Origin.SetScale3D(FVector::OneVector);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.ObjectFlags |= RF_Transient;
#if WITH_EDITOR
	SpawnParams.bHideFromSceneOutliner = true;
#endif

	TArray<AActor*> Spawned;
	UDungeonSubsys::SpawnLayoutModules(World, *Dungeon, Layout, Origin, SpawnParams, Spawned);
	for (AActor* Actor : Spawned)
	{
		Actor->Tags.Add(PreviewTag);
		PreviewActors.Add(Actor);
	}

	PreviewInfo = UDungeonSubsys::DescribeLayout(Layout);
	if (MapSeedOverride == 0 && Dungeon->MapSeed == 0)
	{
		PreviewInfo += TEXT("  (무작위. Play마다 달라진다. 고정하려면 이 MapSeed를 MapSeedOverride에 넣는다)");
	}
	UE_LOG(LogDungeon, Log, TEXT("던전 미리보기: %s  %s\n%s"), *Dungeon->GetName(), *PreviewInfo, *Layout.ToAsciiString());
}

void ADungeonGridAct::PreviewRandomSeed()
{
	Modify();
	MapSeedOverride = UDungeonSubsys::ResolveSeed(0);
	PreviewDungeon();
}

void ADungeonGridAct::ClearPreview()
{
	DestroyPreviewActors();
	PreviewInfo.Reset();
}

void ADungeonGridAct::DestroyPreviewActors()
{
	PreviewActors.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (IsValid(*It) && It->ActorHasTag(PreviewTag))
		{
			World->DestroyActor(*It);
		}
	}
}

void ADungeonGridAct::Destroyed()
{
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		DestroyPreviewActors();
	}
	Super::Destroyed();
}

#if WITH_EDITOR
void ADungeonGridAct::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetMemberPropertyName();
	const bool bSeedOrDungeon = PropertyName == GET_MEMBER_NAME_CHECKED(ADungeonGridAct, MapSeedOverride)
		|| PropertyName == GET_MEMBER_NAME_CHECKED(ADungeonGridAct, Dungeon)
		|| PropertyName == GET_MEMBER_NAME_CHECKED(ADungeonGridAct, PreviewFloor);
	if (bAutoRefreshPreview && bSeedOrDungeon && PreviewActors.Num() > 0)
	{
		PreviewDungeon();
	}
}

void ADungeonGridAct::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);

	if (bFinished && bAutoRefreshPreview && PreviewActors.Num() > 0)
	{
		PreviewDungeon();
	}
}
#endif
