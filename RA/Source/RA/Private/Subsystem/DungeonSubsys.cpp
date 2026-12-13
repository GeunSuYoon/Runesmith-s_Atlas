#include "Subsystem/DungeonSubsys.h"
#include "GameFramework/Character.h"
#include "Framework/RAProfiling.h"
#include "Subsystem/ObjectPoolSubsys.h"
#include "Subsystem/LoadingScreenSubsys.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GAS/StatAttrSet.h"
#include "Data/DungeonDefinitionDA.h"
#include "Enemy/EnemyChar.h"
#include "Engine/World.h"
#include "GAS/RAGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Level/CrackedWallAct.h"
#include "Level/DungeonDoorAct.h"
#include "Subsystem/EnemyEncounterSubsys.h"
#include "Level/DungeonMarkAct.h"
#include "Level/DungeonModuleAct.h"
#include "Level/DungeonReturnAct.h"
#include "Level/DungeonStairsAct.h"
#include "EngineUtils.h"
#include "Level/RuneShrineAct.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY(LogDungeon);

#if !UE_BUILD_SHIPPING
namespace
{
	// 개발용 (M3-1): 보스층 확인을 빠르게 하려고 층을 바로 옮긴다. 전투 잠금 중에는 RequestFloorChange가 거절한다.
	FAutoConsoleCommandWithWorldAndArgs GoFloorCommand(
		TEXT("RA.GoFloor"),
		TEXT("RA.GoFloor <층 번호(1부터)> — 던전에서 그 층으로 바로 옮긴다(개발용)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UDungeonSubsys* Dungeon = World ? World->GetSubsystem<UDungeonSubsys>() : nullptr;
			if (!Dungeon || !Dungeon->HasDungeon() || Args.IsEmpty())
			{
				UE_LOG(LogDungeon, Warning, TEXT("[Dev] RA.GoFloor: 던전이 없거나 층 번호가 없습니다."));
				return;
			}
			const int32 Floor = FCString::Atoi(*Args[0]) - 1;
			const bool bOk = Dungeon->RequestFloorChange(Floor);
			UE_LOG(LogDungeon, Log, TEXT("[Dev] RA.GoFloor %d: %s"), Floor + 1, bOk ? TEXT("이동") : TEXT("거절(범위 밖·전투 잠금·같은 층)"));
		}));
}
#endif

namespace DungeonGen
{
	// MapSeed에서 갈라 쓰는 보조 난수열. 모듈·표식 데이터를 바꿔도 칸 연결은 바뀌지 않게 따로 쓴다.
	constexpr int32 ModuleSalt = 0x4D6F64;	// "Mod"
	constexpr int32 MarkSalt = 0x4D726B;	// "Mrk"
	constexpr int32 FloorSalt = 0x466C72;	// "Flr"

	const EDungeonDir AllDirs[] = { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West };

	/** 가중치 비율로 인덱스 하나를 고른다. 가중치 합이 0이면 INDEX_NONE */
	int32 PickWeighted(const TArray<float>& Weights, FRandomStream& Stream)
	{
		float Total = 0.f;
		for (const float Weight : Weights)
		{
			Total += FMath::Max(Weight, 0.f);
		}
		if (Total <= 0.f)
		{
			return INDEX_NONE;
		}

		float Roll = Stream.FRandRange(0.f, Total);
		for (int32 Index = 0; Index < Weights.Num(); ++Index)
		{
			const float Weight = FMath::Max(Weights[Index], 0.f);
			if (Weight > 0.f && Roll < Weight)
			{
				return Index;
			}
			Roll -= Weight;
		}

		// 부동소수 오차: 마지막 양수 가중치
		for (int32 Index = Weights.Num() - 1; Index >= 0; --Index)
		{
			if (Weights[Index] > 0.f)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** 조건을 통과한 행 중에서 Weight 비율로 행 이름 하나를 고른다. */
	template <typename RowType, typename FilterType>
	FName PickWeightedRow(const UDataTable* Table, FRandomStream& Stream, FilterType&& Filter)
	{
		if (!Table)
		{
			return NAME_None;
		}

		TArray<FName> Names;
		TArray<float> Weights;
		for (const FName& RowName : Table->GetRowNames())
		{
			const RowType* Row = Table->FindRow<RowType>(RowName, TEXT("DungeonGen"), false);
			if (Row && Filter(*Row))
			{
				Names.Add(RowName);
				Weights.Add(Row->Weight);
			}
		}

		const int32 Picked = PickWeighted(Weights, Stream);
		return Names.IsValidIndex(Picked) ? Names[Picked] : NAME_None;
	}

	/** Start에서 일반 통로만 따라간 칸 수. 못 가는 칸은 INDEX_NONE */
	TArray<int32> PassageDistances(const FDungeonLayout& Layout, const FIntPoint& Start)
	{
		TArray<int32> Distances;
		Distances.Init(INDEX_NONE, Layout.Cells.Num());
		if (!Layout.IsInside(Start))
		{
			return Distances;
		}

		TArray<FIntPoint> Queue;
		Queue.Add(Start);
		Distances[Layout.ToIndex(Start)] = 0;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint Current = Queue[Head];
			const FDungeonCell& Cell = Layout.Cells[Layout.ToIndex(Current)];
			for (const EDungeonDir Dir : AllDirs)
			{
				if (Cell.GetEdge(Dir) != EDungeonEdge::Passage)
				{
					continue;
				}
				const FIntPoint Next = Current + FDungeonLayout::DirOffset(Dir);
				if (Layout.IsInside(Next) && Distances[Layout.ToIndex(Next)] == INDEX_NONE)
				{
					Distances[Layout.ToIndex(Next)] = Distances[Layout.ToIndex(Current)] + 1;
					Queue.Add(Next);
				}
			}
		}
		return Distances;
	}

	const FDungeonGridPresetRow* FindPreset(const UDungeonDefinitionDA& Definition, int32 FloorIndex, FName RowName)
	{
		const UDataTable* Table = Definition.GetGridPresetTable(FloorIndex);
		return Table ? Table->FindRow<FDungeonGridPresetRow>(RowName, TEXT("DungeonGen"), false) : nullptr;
	}
}

// ============================================================================
// 생성
// ============================================================================

int32 UDungeonSubsys::GetFloorSeed(int32 Seed, int32 FloorIndex)
{
	return FloorIndex <= 0 ? Seed : (int32)HashCombine((uint32)Seed, (uint32)(DungeonGen::FloorSalt + FloorIndex));
}

bool UDungeonSubsys::GenerateLayout(const UDungeonDefinitionDA& Definition, int32 MapSeed, int32 FloorIndex, FDungeonLayout& OutLayout)
{
	using namespace DungeonGen;

	OutLayout = FDungeonLayout();
	FloorIndex = FMath::Clamp(FloorIndex, 0, Definition.GetNumFloors() - 1);
	const int32 FloorSeed = GetFloorSeed(MapSeed, FloorIndex);
	FRandomStream Terrain(FloorSeed);

	// 층 설정. 층 정의가 없으면(1개 층 던전) 필수·선택 표식을 모두 놓는다.
	const FDungeonFloorDef* FloorDef = Definition.GetFloor(FloorIndex);
	const bool bPlaceRequiredMarks = FloorDef ? FloorDef->bPlaceRequiredMarks : true;
	const bool bPlaceOptionalMarks = FloorDef ? FloorDef->bPlaceOptionalMarks : true;
	const bool bHasExit = FloorIndex < Definition.GetNumFloors() - 1;

	// 1. 격자 프리셋 고르기
	const FName PresetName = PickWeightedRow<FDungeonGridPresetRow>(Definition.GetGridPresetTable(FloorIndex), Terrain, [](const FDungeonGridPresetRow&) { return true; });
	const FDungeonGridPresetRow* Preset = FindPreset(Definition, FloorIndex, PresetName);
	if (!Preset)
	{
		UE_LOG(LogDungeon, Error, TEXT("%s: %d층 격자 프리셋 테이블에 쓸 수 있는 행이 없습니다."), *Definition.GetName(), FloorIndex + 1);
		return false;
	}

	OutLayout.MapSeed = MapSeed;
	OutLayout.FloorIndex = FloorIndex;
	OutLayout.PresetRowName = PresetName;
	OutLayout.GridSize = FIntPoint(FMath::Max(Preset->GridSize.X, 1), FMath::Max(Preset->GridSize.Y, 1));
	OutLayout.EntranceCoord = FIntPoint(
		FMath::Clamp(Preset->EntranceCoord.X, 0, OutLayout.GridSize.X - 1),
		FMath::Clamp(Preset->EntranceCoord.Y, 0, OutLayout.GridSize.Y - 1));

	const int32 TotalCells = OutLayout.GridSize.X * OutLayout.GridSize.Y;
	OutLayout.Cells.SetNum(TotalCells);
	for (int32 Y = 0; Y < OutLayout.GridSize.Y; ++Y)
	{
		for (int32 X = 0; X < OutLayout.GridSize.X; ++X)
		{
			FDungeonCell& Cell = OutLayout.Cells[OutLayout.ToIndex(FIntPoint(X, Y))];
			Cell.Coord = FIntPoint(X, Y);
			Cell.Edges.Init(EDungeonEdge::Wall, 4);
		}
	}

	// 2. 입구에서 나무 모양으로 칸을 넓힌다. 나무의 간선이 모두 일반 통로라서 모든 칸이 입구와 이어진다.
	const int32 MinCells = FMath::Clamp(Preset->MinActiveCells, 1, TotalCells);
	const int32 MaxCells = FMath::Clamp(Preset->MaxActiveCells, MinCells, TotalCells);
	const int32 TargetCells = Terrain.RandRange(MinCells, MaxCells);

	TArray<FIntPoint> Active;
	Active.Add(OutLayout.EntranceCoord);
	OutLayout.FindCell(OutLayout.EntranceCoord)->Role = EDungeonCellRole::Corridor;

	auto FreeDirs = [&OutLayout](const FIntPoint& Coord)
	{
		TArray<EDungeonDir> Dirs;
		for (const EDungeonDir Dir : AllDirs)
		{
			const FDungeonCell* Next = OutLayout.FindCell(Coord + FDungeonLayout::DirOffset(Dir));
			if (Next && !Next->IsActive())
			{
				Dirs.Add(Dir);
			}
		}
		return Dirs;
	};

	FIntPoint Last = OutLayout.EntranceCoord;
	while (Active.Num() < TargetCells)
	{
		FIntPoint Source = Last;
		TArray<EDungeonDir> Dirs = FreeDirs(Source);
		if (Dirs.Num() == 0 || Terrain.FRand() >= Preset->WindingChance)
		{
			TArray<FIntPoint> Growable;
			for (const FIntPoint& Coord : Active)
			{
				if (FreeDirs(Coord).Num() > 0)
				{
					Growable.Add(Coord);
				}
			}
			if (Growable.Num() == 0)
			{
				break;
			}
			Source = Growable[Terrain.RandRange(0, Growable.Num() - 1)];
			Dirs = FreeDirs(Source);
		}

		const EDungeonDir Dir = Dirs[Terrain.RandRange(0, Dirs.Num() - 1)];
		const FIntPoint Next = Source + FDungeonLayout::DirOffset(Dir);
		OutLayout.FindCell(Next)->Role = EDungeonCellRole::Corridor;
		OutLayout.SetEdgeBoth(Source, Dir, EDungeonEdge::Passage);
		Active.Add(Next);
		Last = Next;
	}

	// 3. 고리 통로. 북·동쪽만 봐서 이웃 쌍을 한 번씩만 본다.
	for (const FIntPoint& Coord : Active)
	{
		for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East })
		{
			const FDungeonCell* Next = OutLayout.FindCell(Coord + FDungeonLayout::DirOffset(Dir));
			if (Next && Next->IsActive() && OutLayout.FindCell(Coord)->GetEdge(Dir) == EDungeonEdge::Wall
				&& Terrain.FRand() < Preset->LoopPassageChance)
			{
				OutLayout.SetEdgeBoth(Coord, Dir, EDungeonEdge::Passage);
			}
		}
	}

	// 4. 금 간 벽. 모든 칸이 이미 일반 통로로 이어져 있으므로, 남은 이웃 쌍 중 돌아가는 길이 긴 곳을 고른다. (README 7.2)
	{
		struct FCandidate { FIntPoint Coord; EDungeonDir Dir; };
		TArray<FCandidate> Candidates;
		for (const FIntPoint& Coord : Active)
		{
			const TArray<int32> Distances = PassageDistances(OutLayout, Coord);
			for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East })
			{
				const FIntPoint NextCoord = Coord + FDungeonLayout::DirOffset(Dir);
				const FDungeonCell* Next = OutLayout.FindCell(NextCoord);
				if (!Next || !Next->IsActive() || OutLayout.FindCell(Coord)->GetEdge(Dir) != EDungeonEdge::Wall)
				{
					continue;
				}
				const int32 Detour = Distances[OutLayout.ToIndex(NextCoord)];
				if (Detour != INDEX_NONE && Detour >= Preset->MinCrackedWallDetour)
				{
					Candidates.Add({ Coord, Dir });
				}
			}
		}

		for (int32 Count = 0; Count < Preset->CrackedWallCount && Candidates.Num() > 0; ++Count)
		{
			const int32 Picked = Terrain.RandRange(0, Candidates.Num() - 1);
			OutLayout.SetEdgeBoth(Candidates[Picked].Coord, Candidates[Picked].Dir, EDungeonEdge::CrackedWall);
			Candidates.RemoveAt(Picked);
		}
	}

	// 5. 입구에서의 거리 (일반 통로만)
	{
		const TArray<int32> Distances = PassageDistances(OutLayout, OutLayout.EntranceCoord);
		for (const FIntPoint& Coord : Active)
		{
			OutLayout.FindCell(Coord)->DistanceFromEntrance = Distances[OutLayout.ToIndex(Coord)];
		}
	}

	// 6. 칸 역할: 입구, 필수 칸(필수 표식 수만큼, 먼 곳 우선), 나머지는 방/통로
	OutLayout.FindCell(OutLayout.EntranceCoord)->Role = EDungeonCellRole::Entrance;

	TArray<FName> RequiredMarks;
	if (Definition.MarkTable && bPlaceRequiredMarks)
	{
		for (const FName& RowName : Definition.MarkTable->GetRowNames())
		{
			const FDungeonMarkRow* Row = Definition.MarkTable->FindRow<FDungeonMarkRow>(RowName, TEXT("DungeonGen"), false);
			if (Row && Row->bRequired)
			{
				RequiredMarks.Add(RowName);
			}
		}
	}

	{
		TArray<FIntPoint> FarCells;
		TArray<FIntPoint> NearCells;
		for (const FIntPoint& Coord : Active)
		{
			if (Coord == OutLayout.EntranceCoord)
			{
				continue;
			}
			(OutLayout.FindCell(Coord)->DistanceFromEntrance >= Preset->RequiredMinDistance ? FarCells : NearCells).Add(Coord);
		}
		// 먼 칸이 모자라면 가까운 칸 중 가장 먼 곳부터 쓴다.
		NearCells.StableSort([&OutLayout](const FIntPoint& A, const FIntPoint& B)
		{
			return OutLayout.FindCell(A)->DistanceFromEntrance > OutLayout.FindCell(B)->DistanceFromEntrance;
		});

		for (int32 Index = 0; Index < RequiredMarks.Num(); ++Index)
		{
			FIntPoint Picked;
			if (FarCells.Num() > 0)
			{
				const int32 PickIndex = Terrain.RandRange(0, FarCells.Num() - 1);
				Picked = FarCells[PickIndex];
				FarCells.RemoveAt(PickIndex);
			}
			else if (NearCells.Num() > 0)
			{
				Picked = NearCells[0];
				NearCells.RemoveAt(0);
			}
			else
			{
				UE_LOG(LogDungeon, Warning, TEXT("%s: 필수 표식 %d개를 놓을 칸이 모자랍니다."), *Definition.GetName(), RequiredMarks.Num());
				break;
			}
			OutLayout.FindCell(Picked)->Role = EDungeonCellRole::Required;
			OutLayout.RequiredCoords.Add(Picked);
		}
	}

	// 6-1. 아래층 계단 칸: 입구·필수 칸을 뺀 칸 중 입구에서 가장 먼 곳 (같으면 무작위)
	if (bHasExit)
	{
		TArray<FIntPoint> Farthest;
		int32 BestDistance = INDEX_NONE;
		for (const FIntPoint& Coord : Active)
		{
			const FDungeonCell* Cell = OutLayout.FindCell(Coord);
			if (Cell->Role != EDungeonCellRole::Corridor)
			{
				continue;
			}
			if (Cell->DistanceFromEntrance > BestDistance)
			{
				BestDistance = Cell->DistanceFromEntrance;
				Farthest.Reset();
			}
			if (Cell->DistanceFromEntrance == BestDistance)
			{
				Farthest.Add(Coord);
			}
		}

		if (Farthest.Num() > 0)
		{
			const FIntPoint ExitCoord = Farthest[Terrain.RandRange(0, Farthest.Num() - 1)];
			OutLayout.FindCell(ExitCoord)->Role = EDungeonCellRole::Exit;
			OutLayout.ExitCoord = ExitCoord;
			OutLayout.bHasExit = true;
		}
		else
		{
			UE_LOG(LogDungeon, Warning, TEXT("%s: %d층에 아래층 계단 칸을 놓을 자리가 없습니다."), *Definition.GetName(), FloorIndex + 1);
		}
	}

	for (const FIntPoint& Coord : Active)
	{
		FDungeonCell* Cell = OutLayout.FindCell(Coord);
		if (Cell->Role == EDungeonCellRole::Corridor && Terrain.FRand() < Preset->ChamberChance)
		{
			Cell->Role = EDungeonCellRole::Chamber;
		}
	}

	// 6-2. 보스 칸 (M3-1): 보스층이고 보스가 지정됐으면 입구·계단 칸을 뺀 칸 중 입구에서 가장 먼 칸(같으면 Active 순서상 처음).
	// 난수를 쓰지 않아 다른 지형 결과가 바뀌지 않는다.
	if (FloorDef && FloorDef->bIsBossFloor && !FloorDef->BossClass.IsNull())
	{
		int32 BestDistance = INDEX_NONE;
		for (const FIntPoint& Coord : Active)
		{
			const FDungeonCell* Cell = OutLayout.FindCell(Coord);
			if (Cell->Role != EDungeonCellRole::Entrance && Cell->Role != EDungeonCellRole::Exit && Cell->DistanceFromEntrance > BestDistance)
			{
				BestDistance = Cell->DistanceFromEntrance;
				OutLayout.BossCoord = Coord;
				OutLayout.bHasBoss = true;
			}
		}
		if (!OutLayout.bHasBoss)
		{
			UE_LOG(LogDungeon, Warning, TEXT("%s: %d층(보스층)에 보스 칸을 놓을 자리가 없습니다."), *Definition.GetName(), FloorIndex + 1);
		}
	}

	// 7. 모듈 고르기 (보조 난수열)
	{
		FRandomStream ModuleStream((int32)HashCombine((uint32)FloorSeed, (uint32)ModuleSalt));
		for (const FIntPoint& Coord : Active)
		{
			FDungeonCell* Cell = OutLayout.FindCell(Coord);
			TArray<int32> Indices;
			TArray<float> Weights;
			for (int32 Index = 0; Index < Definition.Modules.Num(); ++Index)
			{
				if (Definition.Modules[Index].Role == Cell->Role)
				{
					Indices.Add(Index);
					Weights.Add(Definition.Modules[Index].Weight);
				}
			}

			const int32 Picked = PickWeighted(Weights, ModuleStream);
			if (Indices.IsValidIndex(Picked))
			{
				Cell->ModuleIndex = Indices[Picked];
				Cell->bIsRoom = Definition.Modules[Cell->ModuleIndex].bIsRoom;
			}
			else
			{
				Cell->ModuleIndex = INDEX_NONE;
				Cell->bIsRoom = Cell->Role == EDungeonCellRole::Chamber || Cell->Role == EDungeonCellRole::Required;
			}
		}
	}

	// 8. 표식 (보조 난수열). 필수 표식은 필수 칸에, 나머지는 입구·필수 칸이 아닌 빈 칸에.
	{
		FRandomStream MarkStream((int32)HashCombine((uint32)FloorSeed, (uint32)MarkSalt));
		auto AddMark = [&OutLayout, &Definition](const FIntPoint& Coord, FName RowName)
		{
			OutLayout.FindCell(Coord)->MarkRowName = RowName;

			FDungeonPlacement Placement;
			Placement.Kind = EDungeonPlacementKind::Mark;
			Placement.Coord = Coord;
			Placement.RowName = RowName;
			if (const FDungeonMarkRow* Row = Definition.MarkTable->FindRow<FDungeonMarkRow>(RowName, TEXT("DungeonGen"), false))
			{
				Placement.ActorClass = Row->ActorClass;
			}
			OutLayout.MarkPlacements.Add(Placement);
		};

		for (int32 Index = 0; Index < OutLayout.RequiredCoords.Num(); ++Index)
		{
			AddMark(OutLayout.RequiredCoords[Index], RequiredMarks[Index]);
		}

		TArray<FIntPoint> FreeCells;
		for (const FIntPoint& Coord : Active)
		{
			const FDungeonCell* Cell = OutLayout.FindCell(Coord);
			if (bPlaceOptionalMarks && Cell->Role != EDungeonCellRole::Entrance && Cell->Role != EDungeonCellRole::Required && Cell->Role != EDungeonCellRole::Exit)
			{
				FreeCells.Add(Coord);
			}
		}

		// 선택 표식은 비복원 추출한다. 한 지형에 같은 표식이 두 번 나오지 않는다.
		// 후보 순서는 테이블 행 순서로 고정되어 있어 같은 MapSeed면 같은 결과가 나온다.
		TArray<FName> OptionalNames;
		TArray<float> OptionalWeights;
		const TArray<FName> MarkRowNames = Definition.MarkTable ? Definition.MarkTable->GetRowNames() : TArray<FName>();
		for (const FName& RowName : MarkRowNames)
		{
			const FDungeonMarkRow* Row = Definition.MarkTable->FindRow<FDungeonMarkRow>(RowName, TEXT("DungeonGen"), false);
			if (Row && !Row->bRequired)
			{
				OptionalNames.Add(RowName);
				OptionalWeights.Add(Row->Weight);
			}
		}

		for (int32 Count = 0; Count < Preset->OptionalMarkCount && FreeCells.Num() > 0; ++Count)
		{
			const int32 Picked = PickWeighted(OptionalWeights, MarkStream);
			if (!OptionalNames.IsValidIndex(Picked))
			{
				break;
			}
			const FName RowName = OptionalNames[Picked];
			OptionalNames.RemoveAt(Picked);
			OptionalWeights.RemoveAt(Picked);

			const int32 CellIndex = MarkStream.RandRange(0, FreeCells.Num() - 1);
			AddMark(FreeCells[CellIndex], RowName);
			FreeCells.RemoveAt(CellIndex);
		}
	}

	return true;
}

void UDungeonSubsys::GeneratePlacements(const UDungeonDefinitionDA& Definition, const FDungeonLayout& Layout, int32 InRunSeed, TArray<FDungeonPlacement>& OutPlacements)
{
	using namespace DungeonGen;

	OutPlacements.Reset();
	const FDungeonGridPresetRow* Preset = FindPreset(Definition, Layout.FloorIndex, Layout.PresetRowName);
	if (!Preset || !Layout.IsValid())
	{
		return;
	}

	FRandomStream Run(GetFloorSeed(InRunSeed, Layout.FloorIndex));
	const float Radius = Definition.CellSize * 0.5f * FMath::Clamp(Definition.SpawnAreaRatio, 0.f, 1.f);
	auto RandomOffset = [&Run, Radius]()
	{
		return FVector2D(Run.FRandRange(-Radius, Radius), Run.FRandRange(-Radius, Radius));
	};
	auto AddPlacement = [&OutPlacements, &RandomOffset](EDungeonPlacementKind Kind, const FIntPoint& Coord, FName RowName, const UDataTable* Table)
	{
		FDungeonPlacement Placement;
		Placement.Kind = Kind;
		Placement.Coord = Coord;
		Placement.RowName = RowName;
		Placement.LocalOffset = RandomOffset();
		if (const FDungeonSpawnRow* Row = Table->FindRow<FDungeonSpawnRow>(RowName, TEXT("DungeonGen"), false))
		{
			Placement.ActorClass = Row->ActorClass;
		}
		OutPlacements.Add(Placement);
	};
	auto AnyRow = [](const FDungeonSpawnRow&) { return true; };

	for (const FDungeonCell& Cell : Layout.Cells)
	{
		if (!Cell.IsActive() || Cell.Role == EDungeonCellRole::Entrance)
		{
			continue;
		}

		if (Definition.EnemyTable && Run.FRand() < Preset->EnemyCellChance)
		{
			const int32 MinCount = FMath::Max(Preset->MinEnemiesPerCell, 0);
			const int32 Count = Run.RandRange(MinCount, FMath::Max(Preset->MaxEnemiesPerCell, MinCount));
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FName RowName = PickWeightedRow<FDungeonSpawnRow>(Definition.EnemyTable, Run, AnyRow);
				if (!RowName.IsNone())
				{
					AddPlacement(EDungeonPlacementKind::Enemy, Cell.Coord, RowName, Definition.EnemyTable);
				}
			}
		}

		if (Definition.DiscoveryTable && Run.FRand() < Preset->DiscoveryCellChance)
		{
			const FName RowName = PickWeightedRow<FDungeonSpawnRow>(Definition.DiscoveryTable, Run, AnyRow);
			if (!RowName.IsNone())
			{
				AddPlacement(EDungeonPlacementKind::Discovery, Cell.Coord, RowName, Definition.DiscoveryTable);
			}
		}
	}

	// 보스 (M3-1): 맨 뒤에 더해 다른 배치의 번호(PlacementIndex)와 난수 순서를 바꾸지 않는다. 칸 중심에 놓는다.
	if (Layout.bHasBoss)
	{
		if (const FDungeonFloorDef* FloorDef = Definition.GetFloor(Layout.FloorIndex))
		{
			FDungeonPlacement Boss;
			Boss.Kind = EDungeonPlacementKind::Enemy;
			Boss.Coord = Layout.BossCoord;
			Boss.RowName = BossPlacementRowName;
			Boss.ActorClass = TSoftClassPtr<AActor>(FloorDef->BossClass.ToSoftObjectPath());
			OutPlacements.Add(Boss);
		}
	}
}

int32 UDungeonSubsys::ResolveSeed(int32 Seed)
{
	while (Seed == 0)
	{
		// 부호 비트를 지워 무작위 시드는 항상 양수(1 ~ int32 최댓값)로 만든다. 지도·거점 화면에 음수로 보이지 않게 한다.
		Seed = (int32)(HashCombine(GetTypeHash(FDateTime::UtcNow().GetTicks()), (uint32)FMath::Rand()) & 0x7FFFFFFFu);
	}
	return Seed;
}

// ============================================================================
// 월드 배치
// ============================================================================

bool UDungeonSubsys::BuildDungeon(UDungeonDefinitionDA* InDefinition, int32 MapSeed, int32 InRunSeed, const FTransform& Origin)
{
	return BuildDungeonInternal(InDefinition, MapSeed, InRunSeed, Origin, nullptr);
}

bool UDungeonSubsys::BuildDungeonInternal(UDungeonDefinitionDA* InDefinition, int32 MapSeed, int32 InRunSeed, const FTransform& Origin,
	const FDungeonMapRecord* CarriedRecord)
{
	RA_PROFILE_SCOPE(RA_BuildDungeon);
	// 오브젝트 풀 웜업: 처음 지을 때 던전 정의의 목록만큼 미리 만든다(이미 있으면 모자란 만큼만).
	if (InDefinition)
	{
		if (UObjectPoolSubsys* Pool = GetWorld() ? GetWorld()->GetSubsystem<UObjectPoolSubsys>() : nullptr)
		{
			Pool->Warmup(InDefinition->PoolWarmup);
		}
	}
	// 호출자가 현재 던전 기록을 넘겨도 ClearDungeon 뒤에 그 기록을 쓸 수 있게 한다.
	FDungeonMapRecord CurrentRecord;
	if (CarriedRecord == &MapRecord)
	{
		CurrentRecord = MoveTemp(MapRecord);
		CarriedRecord = &CurrentRecord;
	}
	ClearDungeon();
	if (!InDefinition)
	{
		UE_LOG(LogDungeon, Error, TEXT("BuildDungeon: 던전 정의가 없습니다."));
		return false;
	}

	Definition = InDefinition;
	BaseMapSeed = CarriedRecord ? CarriedRecord->MapSeed : ResolveSeed(MapSeed != 0 ? MapSeed : InDefinition->MapSeed);
	RunSeed = ResolveSeed(InRunSeed);
	GridOrigin = Origin;
	GridOrigin.SetScale3D(FVector::OneVector);

	MapRecord = FDungeonMapRecord();
	MapRecord.MapSeed = BaseMapSeed;
	MapRecord.Floors.SetNum(Definition->GetNumFloors());
	FloorLayouts.SetNum(Definition->GetNumFloors());
	if (CarriedRecord)
	{
		const int32 SharedFloorCount = FMath::Min(MapRecord.Floors.Num(), CarriedRecord->Floors.Num());
		for (int32 FloorIndex = 0; FloorIndex < SharedFloorCount; ++FloorIndex)
		{
			FDungeonFloorRecord& FloorRecord = MapRecord.Floors[FloorIndex];
			FloorRecord.VisitedCells = CarriedRecord->Floors[FloorIndex].VisitedCells;
			FloorRecord.SurveyedMarks = CarriedRecord->Floors[FloorIndex].SurveyedMarks;

			// 지도에 남은 부순 벽은 BuildFloor가 처음부터 통로로 짓는다. 끄면 출정마다 다시 막힌다.
			if (Definition->bKeepOpenedWallsInMap)
			{
				FloorRecord.OpenedWalls = CarriedRecord->Floors[FloorIndex].OpenedWalls;
			}

			// 재출정 직후에도 지도 화면에서 이전에 기록한 층을 볼 수 있게 지형만 캐시한다. (부순 벽은 통로로)
			if (FloorIndex > 0 && (!FloorRecord.VisitedCells.IsEmpty() || !FloorRecord.SurveyedMarks.IsEmpty()))
			{
				FDungeonLayout& CachedLayout = FloorLayouts[FloorIndex];
				if (GenerateLayout(*Definition, BaseMapSeed, FloorIndex, CachedLayout))
				{
					for (const FDungeonEdgeKey& Opened : FloorRecord.OpenedWalls)
					{
						CachedLayout.SetEdgeBoth(Opened.Coord, Opened.Dir, EDungeonEdge::Passage);
					}
				}
			}
		}
		UE_LOG(LogDungeon, Log, TEXT("지도 들고 출정: MapSeed=%d, 미리 그린 칸 %d개, 표식 %d개, 부순 벽 %d개"),
			BaseMapSeed, MapRecord.GetTotalVisitedCells(), MapRecord.GetTotalSurveyedMarks(), MapRecord.GetTotalOpenedWalls());
	}

	if (!BuildFloor(0))
	{
		ClearDungeon();
		return false;
	}

	OnDungeonBuilt.Broadcast();
	return true;
}

bool UDungeonSubsys::BuildFloor(int32 FloorIndex, bool bArriveAtExit)
{
	RA_PROFILE_SCOPE(RA_BuildFloor);
	RA_PROFILE_MARK(TEXT("RA BuildFloor %d"), FloorIndex + 1);
	if (!Definition)
	{
		return false;
	}

	FDungeonLayout NewLayout;
	if (!GenerateLayout(*Definition, BaseMapSeed, FloorIndex, NewLayout))
	{
		return false;
	}

	DestroySpawnedActors();
	ResetCombatLock();
	bBossReturnSpawned = false;
	Layout = MoveTemp(NewLayout);
	CurrentFloor = Layout.FloorIndex;
	bHasPlayerCell = false;
	PlayerCell = FIntPoint(INDEX_NONE, INDEX_NONE);

	// 이번 출정에서 이미 부순 금 간 벽은 통로로 되살린다. (벽 액터가 생기지 않는다)
	for (const FDungeonEdgeKey& Opened : GetCurrentFloorRecord().OpenedWalls)
	{
		Layout.SetEdgeBoth(Opened.Coord, Opened.Dir, EDungeonEdge::Passage);
	}

	if (FloorLayouts.IsValidIndex(CurrentFloor))
	{
		FloorLayouts[CurrentFloor] = Layout;
	}

	// 필요할 때 짓기: 봉쇄가 켜져 있을 때만(봉쇄가 없으면 통로 너머가 다 보인다). 모듈은 아래 UpdateModuleStreaming이 짓는다.
	bOnDemandModules = Definition->bSpawnModulesOnDemand && Definition->bSealUnopenedCells;
	ArrivalCell = (bArriveAtExit && Layout.bHasExit) ? Layout.ExitCoord : Layout.EntranceCoord;
	if (!bOnDemandModules)
	{
		SpawnModules();
	}

	TArray<FDungeonPlacement> RunPlacements;
	GeneratePlacements(*Definition, Layout, RunSeed, RunPlacements);
	// 이번 출정에서 이 층에서 이미 끝낸 전투 칸은 적을 다시 놓지 않는다(2026-11-30 사용자 요청).
	const FFloorRunState& FloorState = RunFloorStates.FindOrAdd(CurrentFloor);
	for (int32 PlacementIndex = 0; PlacementIndex < RunPlacements.Num(); ++PlacementIndex)
	{
		FDungeonPlacement& Placement = RunPlacements[PlacementIndex];
		Placement.PlacementIndex = PlacementIndex;
		if (Placement.Kind == EDungeonPlacementKind::Enemy && FloorState.ClearedCells.Contains(Placement.Coord))
		{
			continue;
		}
		// 전투 잠금이면 적은 플레이어가 그 칸에 들어와 문이 닫힌 뒤 스폰한다(UpdateCombatLock).
		if (Definition->bLockCellsDuringCombat && Placement.Kind == EDungeonPlacementKind::Enemy)
		{
			PendingEnemies.FindOrAdd(Placement.Coord).Add(Placement);
			continue;
		}
		// 적이 있는 칸의 발견물(룬 성소 등)은 그 칸 전투가 끝나 문이 열릴 때 스폰한다(2026-11-30 사용자 결정).
		// GeneratePlacements는 칸마다 적을 먼저 넣으므로 여기서 그 칸의 대기 적 여부를 알 수 있다.
		if (Definition->bLockCellsDuringCombat && Placement.Kind == EDungeonPlacementKind::Discovery && PendingEnemies.Contains(Placement.Coord))
		{
			PendingRewards.FindOrAdd(Placement.Coord).Add(Placement);
			UE_LOG(LogDungeon, Log, TEXT("발견물 %s 칸 (%d,%d): 전투 후 등장"), *Placement.RowName.ToString(), Placement.Coord.X, Placement.Coord.Y);
			continue;
		}
		if (Placement.Kind == EDungeonPlacementKind::Discovery)
		{
			UE_LOG(LogDungeon, Log, TEXT("발견물 %s 칸 (%d,%d): 바로 등장(적 없는 칸)"), *Placement.RowName.ToString(), Placement.Coord.X, Placement.Coord.Y);
		}
		if (bOnDemandModules)
		{
			DeferredPlacements.FindOrAdd(Placement.Coord).Add(Placement);
			continue;
		}
		SpawnLayoutPlacement(Placement);
	}

	// 표식도 적이 있는 칸이면 그 칸 전투가 끝난 뒤 놓는다(2026-11-30 사용자 결정). 배치 자체는 MapSeed 그대로다.
	for (const FDungeonPlacement& Placement : Layout.MarkPlacements)
	{
		if (Definition->bLockCellsDuringCombat && PendingEnemies.Contains(Placement.Coord))
		{
			PendingRewards.FindOrAdd(Placement.Coord).Add(Placement);
			UE_LOG(LogDungeon, Log, TEXT("표식 %s 칸 (%d,%d): 전투 후 등장"), *Placement.RowName.ToString(), Placement.Coord.X, Placement.Coord.Y);
			continue;
		}
		if (bOnDemandModules)
		{
			DeferredPlacements.FindOrAdd(Placement.Coord).Add(Placement);
			continue;
		}
		SpawnLayoutPlacement(Placement);
	}

	// 필요할 때 짓기: 열린 칸·도착 칸과 그 이웃을 지금 짓는다(대기 중인 발견물·표식도 그 칸을 지을 때 놓인다).
	if (bOnDemandModules)
	{
		UpdateModuleStreaming();
	}

	UE_LOG(LogDungeon, Log, TEXT("던전 %d/%d층 생성: %s  %s  RunSeed=%d  적·발견물 %d\n%s"),
		CurrentFloor + 1, GetNumFloors(), *Definition->GetName(), *DescribeLayout(Layout), RunSeed, RunPlacements.Num(), *Layout.ToAsciiString());

	RefreshSealDoors();
	SpawnBossReturnPointIfCleared();
	OnFloorChanged.Broadcast(CurrentFloor);
	return true;
}

FVector UDungeonSubsys::GridToWorld(const FTransform& Origin, float CellSize, FIntPoint Coord)
{
	return Origin.TransformPositionNoScale(FVector(Coord.X * CellSize, Coord.Y * CellSize, 0.f));
}

AActor* UDungeonSubsys::SpawnReturnPoint(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FTransform& Origin, FIntPoint Coord,
	const FActorSpawnParameters& SpawnParams)
{
	if (!World)
	{
		return nullptr;
	}

	UClass* ReturnClass = InDefinition.ReturnClass.LoadSynchronous();
	if (!ReturnClass)
	{
		ReturnClass = ADungeonReturnAct::StaticClass();
	}

	const ADungeonReturnAct* Defaults = ReturnClass->GetDefaultObject<ADungeonReturnAct>();
	const FVector ReturnLocation = GridToWorld(Origin, InDefinition.CellSize, Coord) + Origin.TransformVector(Defaults->GetSpawnOffset());
	return SpawnOrAcquire(World, ReturnClass, FTransform(Origin.Rotator(), ReturnLocation), SpawnParams);
}

void UDungeonSubsys::SpawnBossReturnPointIfCleared()
{
	const FDungeonFloorDef* FloorDef = Definition ? Definition->GetFloor(CurrentFloor) : nullptr;
	if (!FloorDef || !FloorDef->bReturnPointAfterBoss || !Layout.bHasBoss || bBossReturnSpawned)
	{
		return;
	}
	const FFloorRunState* FloorState = RunFloorStates.Find(CurrentFloor);
	if (!FloorState || !FloorState->ClearedCells.Contains(Layout.BossCoord))
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AActor* ReturnPoint = SpawnReturnPoint(GetWorld(), *Definition, GridOrigin, Layout.BossCoord, SpawnParams))
	{
		SpawnedActors.Add(ReturnPoint);
		bBossReturnSpawned = true;
		UE_LOG(LogDungeon, Log, TEXT("보스 처치: %d층 보스 칸 (%d,%d)에 귀환 지점"), CurrentFloor + 1, Layout.BossCoord.X, Layout.BossCoord.Y);
	}
}

void UDungeonSubsys::GetSurveyedMarkRowNames(TArray<FName>& OutRowNames) const
{
	OutRowNames.Reset();
	for (int32 FloorIndex = 0; FloorIndex < MapRecord.Floors.Num(); ++FloorIndex)
	{
		const FDungeonLayout* FloorLayout = FindFloorLayout(FloorIndex);
		if (!FloorLayout)
		{
			continue;
		}
		for (const FIntPoint& Coord : MapRecord.Floors[FloorIndex].SurveyedMarks)
		{
			const FDungeonCell* Cell = FloorLayout->FindCell(Coord);
			if (Cell && !Cell->MarkRowName.IsNone())
			{
				OutRowNames.Add(Cell->MarkRowName);
			}
		}
	}
}

void UDungeonSubsys::SpawnLayoutModules(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FDungeonLayout& InLayout, const FTransform& Origin,
	const FActorSpawnParameters& SpawnParams, TArray<AActor*>& OutActors)
{
	if (!World)
	{
		return;
	}

	UClass* CrackedWallClass = InDefinition.CrackedWallClass.IsNull() ? nullptr : InDefinition.CrackedWallClass.LoadSynchronous();

	for (const FDungeonCell& Cell : InLayout.Cells)
	{
		if (!Cell.IsActive())
		{
			continue;
		}

		if (ADungeonModuleAct* Module = SpawnCellModule(World, InDefinition, Cell, Origin, SpawnParams, !CrackedWallClass))
		{
			OutActors.Add(Module);
		}
		SpawnCellFixtures(World, InDefinition, InLayout, Cell.Coord, Origin, SpawnParams, OutActors);

		// 금 간 벽 액터는 경계 중앙에 하나만 둔다(북·동 변만 본다).
		if (CrackedWallClass)
		{
			for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East })
			{
				if (Cell.GetEdge(Dir) != EDungeonEdge::CrackedWall)
				{
					continue;
				}
				if (AActor* Wall = SpawnCrackedWall(World, CrackedWallClass, InDefinition, Cell.Coord, Dir, Origin, SpawnParams))
				{
					OutActors.Add(Wall);
				}
			}
		}
	}
}

AActor* UDungeonSubsys::SpawnOrAcquire(UWorld* World, UClass* ActorClass, const FTransform& Transform, const FActorSpawnParameters& SpawnParams)
{
	if (!World || !ActorClass)
	{
		return nullptr;
	}
	if (UObjectPoolSubsys* Pool = World->GetSubsystem<UObjectPoolSubsys>())
	{
		return Pool->AcquireActor(ActorClass, Transform, SpawnParams.SpawnCollisionHandlingOverride);
	}
	return World->SpawnActor<AActor>(ActorClass, Transform, SpawnParams);
}

ADungeonModuleAct* UDungeonSubsys::SpawnCellModule(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FDungeonCell& Cell, const FTransform& Origin,
	const FActorSpawnParameters& SpawnParams, bool bFillCrackedWalls)
{
	if (!World || !Cell.IsActive())
	{
		return nullptr;
	}

	TSubclassOf<ADungeonModuleAct> ModuleClass = ADungeonModuleAct::StaticClass();
	if (InDefinition.Modules.IsValidIndex(Cell.ModuleIndex) && InDefinition.Modules[Cell.ModuleIndex].ModuleClass)
	{
		ModuleClass = InDefinition.Modules[Cell.ModuleIndex].ModuleClass;
	}

	ADungeonModuleAct* Module = Cast<ADungeonModuleAct>(SpawnOrAcquire(World, ModuleClass, FTransform(Origin.Rotator(), GridToWorld(Origin, InDefinition.CellSize, Cell.Coord)), SpawnParams));
	if (Module)
	{
		Module->BuildModule(Cell, InDefinition.CellSize, bFillCrackedWalls);
	}
	return Module;
}

void UDungeonSubsys::SpawnCellFixtures(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FDungeonLayout& InLayout, const FIntPoint& Coord,
	const FTransform& Origin, const FActorSpawnParameters& SpawnParams, TArray<AActor*>& OutActors)
{
	if (!World)
	{
		return;
	}

	// 계단: 아래층 계단 칸, 2층부터는 입구에 위층 계단
	const bool bDownStairs = InLayout.bHasExit && Coord == InLayout.ExitCoord;
	const bool bUpStairs = InLayout.FloorIndex > 0 && Coord == InLayout.EntranceCoord;
	if (bDownStairs || bUpStairs)
	{
		UClass* StairsClass = InDefinition.StairsClass.IsNull() ? nullptr : InDefinition.StairsClass.LoadSynchronous();
		if (!StairsClass)
		{
			StairsClass = ADungeonStairsAct::StaticClass();
		}
		auto SpawnStairs = [&](bool bDown)
		{
			ADungeonStairsAct* Stairs = Cast<ADungeonStairsAct>(SpawnOrAcquire(World, StairsClass, FTransform(Origin.Rotator(), GridToWorld(Origin, InDefinition.CellSize, Coord)), SpawnParams));
			if (Stairs)
			{
				Stairs->InitializeStairs(bDown, InLayout.FloorIndex + (bDown ? 1 : -1));
				OutActors.Add(Stairs);
			}
		};
		if (bDownStairs)
		{
			SpawnStairs(true);
		}
		if (bUpStairs)
		{
			SpawnStairs(false);
		}
	}

	if (InLayout.FloorIndex == 0 && Coord == InLayout.EntranceCoord)
	{
		if (AActor* ReturnPoint = SpawnReturnPoint(World, InDefinition, Origin, InLayout.EntranceCoord, SpawnParams))
		{
			OutActors.Add(ReturnPoint);
		}
	}
}

AActor* UDungeonSubsys::SpawnCrackedWall(UWorld* World, UClass* CrackedWallClass, const UDungeonDefinitionDA& InDefinition, const FIntPoint& Coord, EDungeonDir Dir,
	const FTransform& Origin, const FActorSpawnParameters& SpawnParams)
{
	if (!World || !CrackedWallClass)
	{
		return nullptr;
	}

	// 액터의 +X가 북·동쪽 이웃 칸을 향한다.
	const FIntPoint Next = Coord + FDungeonLayout::DirOffset(Dir);
	const FVector Location = (GridToWorld(Origin, InDefinition.CellSize, Coord) + GridToWorld(Origin, InDefinition.CellSize, Next)) * 0.5f;
	const FRotator Rotation = Origin.Rotator() + FRotator(0.f, Dir == EDungeonDir::North ? 0.f : 90.f, 0.f);
	AActor* Wall = SpawnOrAcquire(World, CrackedWallClass, FTransform(Rotation, Location), SpawnParams);
	if (ACrackedWallAct* CrackedWall = Cast<ACrackedWallAct>(Wall))
	{
		CrackedWall->InitializeEdge(Coord, Dir);
	}
	return Wall;
}

FString UDungeonSubsys::DescribeLayout(const FDungeonLayout& InLayout)
{
	return FString::Printf(TEXT("MapSeed=%d  %d층  Preset=%s  지형 CRC=%08X  표식 %d"),
		InLayout.MapSeed, InLayout.FloorIndex + 1, *InLayout.PresetRowName.ToString(), FCrc::StrCrc32(*InLayout.ToSignatureString()), InLayout.MarkPlacements.Num());
}

void UDungeonSubsys::SpawnModules()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	TArray<AActor*> Spawned;
	SpawnLayoutModules(GetWorld(), *Definition, Layout, GridOrigin, SpawnParams, Spawned);
	for (AActor* Actor : Spawned)
	{
		if (ADungeonModuleAct* Module = Cast<ADungeonModuleAct>(Actor))
		{
			Modules.Add(Module);
		}
		else
		{
			SpawnedActors.Add(Actor);
		}
	}
}

AActor* UDungeonSubsys::SpawnPlacement(const FDungeonPlacement& Placement)
{
	RA_PROFILE_SCOPE(RA_SpawnPlacement);
	if (Placement.ActorClass.IsNull())
	{
		return nullptr;
	}

	UClass* ActorClass = nullptr;
	{
		RA_PROFILE_SCOPE(RA_SpawnPlacement_LoadClass);
		ActorClass = Placement.ActorClass.LoadSynchronous();
	}
	if (!ActorClass)
	{
		return nullptr;
	}

	const FVector Location = CellToWorld(Placement.Coord)
		+ GridOrigin.TransformVectorNoScale(FVector(Placement.LocalOffset, 0.f))
		+ GridOrigin.GetRotation().GetUpVector() * Definition->SpawnHeight;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AActor* Spawned = SpawnOrAcquire(GetWorld(), ActorClass, FTransform(GridOrigin.Rotator(), Location), SpawnParams);
	if (Spawned)
	{
		SpawnedActors.Add(Spawned);
	}
	return Spawned;
}

AActor* UDungeonSubsys::SpawnLayoutPlacement(const FDungeonPlacement& Placement)
{
	AActor* Spawned = SpawnPlacement(Placement);
	if (Spawned && Placement.Kind == EDungeonPlacementKind::Discovery && Placement.PlacementIndex != INDEX_NONE)
	{
		SpawnedPlacementIndices.Add(Spawned, Placement.PlacementIndex);
		const FFloorRunState* FloorState = RunFloorStates.Find(CurrentFloor);
		if (FloorState && FloorState->UsedPlacements.Contains(Placement.PlacementIndex))
		{
			if (ARuneShrineAct* Shrine = Cast<ARuneShrineAct>(Spawned))
			{
				Shrine->RestoreUsed();
			}
		}
	}
	if (Placement.Kind == EDungeonPlacementKind::Mark)
	{
		if (ADungeonMarkAct* Mark = Cast<ADungeonMarkAct>(Spawned))
		{
			Mark->InitializeMark(Placement.Coord, Placement.RowName);
		}
	}
	return Spawned;
}

void UDungeonSubsys::DestroySpawnedActors()
{
	for (ADungeonModuleAct* Module : Modules)
	{
		if (IsValid(Module))
		{
			UObjectPoolSubsys::ReleaseOrDestroy(Module);
		}
	}
	for (AActor* Actor : SpawnedActors)
	{
		if (IsValid(Actor))
		{
			UObjectPoolSubsys::ReleaseOrDestroy(Actor);
		}
	}

	Modules.Reset();
	SpawnedActors.Reset();
	SpawnedPlacementIndices.Reset();
	BuiltCells.Reset();
	CellActors.Reset();
	EdgeWalls.Reset();
	DeferredPlacements.Reset();
	HiddenBuildQueue.Reset();
}

void UDungeonSubsys::ClearDungeon()
{
	DestroySpawnedActors();
	ResetCombatLock();

	Definition = nullptr;
	Layout = FDungeonLayout();
	RunSeed = 0;
	BaseMapSeed = 0;
	CurrentFloor = 0;
	PendingFloor = INDEX_NONE;
	MapRecord = FDungeonMapRecord();
	RunEnteredRooms.Reset();
	RunFloorStates.Reset();
	FloorLayouts.Reset();
	bOnDemandModules = false;
	ArrivalCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	bHasPlayerCell = false;
	PlayerCell = FIntPoint(INDEX_NONE, INDEX_NONE);
}

bool UDungeonSubsys::MovePlayerToEntrance()
{
	return MovePlayerToCell(Layout.EntranceCoord);
}

namespace
{
	/**
	 * 층을 다시 지으면 폰이 서 있던 바닥 모듈이 풀에 들어갔다가 다른 칸으로 옮겨진다. 폰이 그 모듈을 바닥(Movement Base)으로
	 * 기억한 채 순간 이동하면 다음 이동 갱신에서 바닥이 움직인 만큼 폰도 끌려가(칸 구석으로) 밀린다. 순간 이동 전에 바닥을 비운다.
	 */
	void TeleportPawn(APawn* Pawn, const FVector& Location, const FRotator* Facing)
	{
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			Character->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
		}
		if (Facing)
		{
			Pawn->SetActorLocationAndRotation(Location, *Facing, false, nullptr, ETeleportType::TeleportPhysics);
		}
		else
		{
			Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

bool UDungeonSubsys::MovePlayerToCell(FIntPoint Coord)
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn || !HasDungeon() || !Layout.IsInside(Coord))
	{
		return false;
	}

	TeleportPawn(Pawn, CellToWorld(Coord) + FVector(0.f, 0.f, Pawn->GetSimpleCollisionHalfHeight() + 5.f), nullptr);
	return true;
}

bool UDungeonSubsys::MovePlayerToStairs(int32 FromFloor, FIntPoint FallbackCell)
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	UWorld* World = GetWorld();
	if (!Pawn || !World || !HasDungeon())
	{
		return false;
	}

	const UObjectPoolSubsys* Pool = World->GetSubsystem<UObjectPoolSubsys>();
	for (TActorIterator<ADungeonStairsAct> It(World); It; ++It)
	{
		ADungeonStairsAct* Stairs = *It;
		if (!IsValid(Stairs) || Stairs->GetTargetFloor() != FromFloor || (Pool && Pool->IsInPool(Stairs)))
		{
			continue;
		}
		const FTransform Arrival = Stairs->GetArrivalTransform();
		const FVector Location = Arrival.GetLocation() + FVector(0.f, 0.f, Pawn->GetSimpleCollisionHalfHeight() + 5.f);
		const FRotator Facing(0.f, Arrival.Rotator().Yaw, 0.f);
		TeleportPawn(Pawn, Location, &Facing);
		if (AController* Controller = Pawn->GetController())
		{
			FRotator Control = Controller->GetControlRotation();
			Control.Yaw = Facing.Yaw;
			Controller->SetControlRotation(Control);
		}
		return true;
	}
	UE_LOG(LogDungeon, Warning, TEXT("계단 도착: %d층에서 온 계단을 못 찾아 칸 (%d,%d)로"), FromFloor + 1, FallbackCell.X, FallbackCell.Y);
	return MovePlayerToCell(FallbackCell);
}

bool UDungeonSubsys::RequestFloorChange(int32 NewFloorIndex)
{
	if (!HasDungeon() || NewFloorIndex < 0 || NewFloorIndex >= GetNumFloors() || NewFloorIndex == CurrentFloor)
	{
		return false;
	}
	// 전투 잠금 중에는 계단으로 빠져나갈 수 없다.
	if (bCombatLocked)
	{
		UE_LOG(LogDungeon, Log, TEXT("전투 잠금 중이라 층을 옮기지 않습니다: 칸 (%d,%d)"), LockedCell.X, LockedCell.Y);
		return false;
	}
	PendingFloor = NewFloorIndex;
	return true;
}

int32 UDungeonSubsys::GetNumFloors() const
{
	return Definition ? Definition->GetNumFloors() : 0;
}

const FDungeonFloorRecord& UDungeonSubsys::GetCurrentFloorRecord() const
{
	static const FDungeonFloorRecord Empty;
	return MapRecord.Floors.IsValidIndex(CurrentFloor) ? MapRecord.Floors[CurrentFloor] : Empty;
}

const FDungeonLayout* UDungeonSubsys::FindFloorLayout(int32 FloorIndex) const
{
	return (FloorLayouts.IsValidIndex(FloorIndex) && FloorLayouts[FloorIndex].IsValid()) ? &FloorLayouts[FloorIndex] : nullptr;
}

const FDungeonFloorRecord* UDungeonSubsys::FindFloorRecord(int32 FloorIndex) const
{
	return MapRecord.Floors.IsValidIndex(FloorIndex) ? &MapRecord.Floors[FloorIndex] : nullptr;
}

FDungeonFloorRecord* UDungeonSubsys::GetCurrentFloorRecordMutable()
{
	return MapRecord.Floors.IsValidIndex(CurrentFloor) ? &MapRecord.Floors[CurrentFloor] : nullptr;
}

bool UDungeonSubsys::SetEdge(FIntPoint Coord, EDungeonDir Dir, EDungeonEdge NewEdge)
{
	const FDungeonCell* Cell = Layout.FindCell(Coord);
	const FDungeonCell* Next = Layout.FindCell(Coord + FDungeonLayout::DirOffset(Dir));
	if (!Cell || !Next || !Cell->IsActive() || !Next->IsActive())
	{
		return false;
	}

	// 금 간 벽이 열리면 이번 출정 동안 기억한다. (층을 다시 지어도 열린 채로)
	if (Cell->GetEdge(Dir) == EDungeonEdge::CrackedWall && NewEdge == EDungeonEdge::Passage)
	{
		if (FDungeonFloorRecord* FloorRecord = GetCurrentFloorRecordMutable())
		{
			FloorRecord->OpenedWalls.Add({ Coord, Dir });
		}
	}

	Layout.SetEdgeBoth(Coord, Dir, NewEdge);
	if (FloorLayouts.IsValidIndex(CurrentFloor))
	{
		FloorLayouts[CurrentFloor].SetEdgeBoth(Coord, Dir, NewEdge);
	}

	UpdateModuleStreaming();
	RefreshSealDoors();

	// 잠긴 칸의 금 간 벽을 전투 중에 부수면 그 틈도 문으로 막는다(봉쇄 문이 이미 있으면 그대로 둔다).
	if (bCombatLocked && NewEdge == EDungeonEdge::Passage && !SealDoors.Contains(MakeEdgeKey(Coord, Dir))
		&& (Coord == LockedCell || Coord + FDungeonLayout::DirOffset(Dir) == LockedCell))
	{
		SpawnLockDoor(Coord, Dir);
	}
	OnEdgeChanged.Broadcast(Coord, Dir, NewEdge);
	return true;
}

int32 UDungeonSubsys::RevealCells(const TArray<FIntPoint>& Coords)
{
	FDungeonFloorRecord* Record = GetCurrentFloorRecordMutable();
	if (!Record)
	{
		return 0;
	}
	const int32 PreviousCount = Record->RevealedCells.Num();
	for (const FIntPoint& Coord : Coords)
	{
		const FDungeonCell* Cell = Layout.FindCell(Coord);
		if (Cell && Cell->IsActive())
		{
			Record->RevealedCells.AddUnique(Coord);
		}
	}
	const int32 AddedCount = Record->RevealedCells.Num() - PreviousCount;
	if (AddedCount > 0)
	{
		OnCellsRevealed.Broadcast();
	}
	return AddedCount;
}

bool UDungeonSubsys::SurveyMark(FIntPoint Coord)
{
	const FDungeonCell* Cell = Layout.FindCell(Coord);
	FDungeonFloorRecord* FloorRecord = GetCurrentFloorRecordMutable();
	if (!Cell || !FloorRecord || Cell->MarkRowName.IsNone() || FloorRecord->IsSurveyed(Coord))
	{
		return false;
	}

	FloorRecord->SurveyedMarks.Add(Coord);
	UE_LOG(LogDungeon, Log, TEXT("표식 조사: %s %d층 칸 (%d,%d)  조사한 표식 %d개"), *Cell->MarkRowName.ToString(), CurrentFloor + 1, Coord.X, Coord.Y, MapRecord.GetTotalSurveyedMarks());
	OnMarkSurveyed.Broadcast(Coord, Cell->MarkRowName);
	return true;
}

// ============================================================================
// 조회
// ============================================================================

bool UDungeonSubsys::GetCell(FIntPoint Coord, FDungeonCell& OutCell) const
{
	if (const FDungeonCell* Cell = Layout.FindCell(Coord))
	{
		OutCell = *Cell;
		return true;
	}
	return false;
}

FVector UDungeonSubsys::CellToWorld(FIntPoint Coord) const
{
	return GridToWorld(GridOrigin, Definition ? Definition->CellSize : 0.f, Coord);
}

bool UDungeonSubsys::WorldToCell(const FVector& WorldLocation, FIntPoint& OutCoord) const
{
	if (!HasDungeon() || !Definition || Definition->CellSize <= 0.f)
	{
		return false;
	}

	const FVector Local = GridOrigin.InverseTransformPositionNoScale(WorldLocation);
	const float Half = Definition->CellSize * 0.5f;
	OutCoord = FIntPoint(FMath::FloorToInt((Local.X + Half) / Definition->CellSize), FMath::FloorToInt((Local.Y + Half) / Definition->CellSize));
	return Layout.IsInside(OutCoord);
}

bool UDungeonSubsys::WorldToGridPosition(const FVector& WorldLocation, FVector2D& OutGridPosition) const
{
	if (!HasDungeon() || !Definition || Definition->CellSize <= 0.f)
	{
		return false;
	}

	const FVector Local = GridOrigin.InverseTransformPositionNoScale(WorldLocation);
	OutGridPosition = FVector2D(Local.X / Definition->CellSize, Local.Y / Definition->CellSize);
	return true;
}

const FDungeonMarkRow* UDungeonSubsys::FindMarkRow(FName RowName) const
{
	if (!Definition || !Definition->MarkTable || RowName.IsNone())
	{
		return nullptr;
	}
	return Definition->MarkTable->FindRow<FDungeonMarkRow>(RowName, TEXT("DungeonSubsys"), false);
}

bool UDungeonSubsys::GetPlayerCell(FIntPoint& OutCoord) const
{
	OutCoord = PlayerCell;
	return bHasPlayerCell;
}

ADungeonModuleAct* UDungeonSubsys::GetModuleAt(FIntPoint Coord) const
{
	for (ADungeonModuleAct* Module : Modules)
	{
		if (IsValid(Module) && Module->GetCell().Coord == Coord)
		{
			return Module;
		}
	}
	return nullptr;
}

// ============================================================================
// 칸 진입
// ============================================================================

void UDungeonSubsys::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	CSV_CUSTOM_STAT_GLOBAL(RA_DungeonModules, Modules.Num(), ECsvCustomStatOp::Set);

	if (!HasDungeon())
	{
		return;
	}

	// 계단 이동은 상호작용 처리 중에 액터를 지우지 않도록 다음 틱에 한다.
	// 로딩 화면이 덮은 뒤 층을 바꾼다(2026-12-13). 덮는 동안에는 입력이 잠긴다.
	if (PendingFloor != INDEX_NONE && !bFloorChangeLoading)
	{
		const int32 ToFloor = PendingFloor;
		PendingFloor = INDEX_NONE;
		bFloorChangeLoading = true;
		TWeakObjectPtr<UDungeonSubsys> WeakThis = this;
		auto Change = [WeakThis, ToFloor]()
		{
			UDungeonSubsys* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}
			Self->bFloorChangeLoading = false;
			const int32 FromFloor = Self->CurrentFloor;
			if (Self->HasDungeon() && ToFloor != FromFloor && Self->BuildFloor(ToFloor, ToFloor < FromFloor))
			{
				// 내려가면 그 층 입구, 올라가면 그 층의 아래층 계단 칸
				Self->MovePlayerToStairs(FromFloor, ToFloor > FromFloor || !Self->Layout.bHasExit ? Self->Layout.EntranceCoord : Self->Layout.ExitCoord);
				UE_LOG(LogDungeon, Log, TEXT("층 이동: %d층 → %d층"), FromFloor + 1, ToFloor + 1);
			}
		};
		ULoadingScreenSubsys* Loading = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<ULoadingScreenSubsys>() : nullptr;
		if (!Loading || !Loading->BeginLoading(Change))
		{
			Change();
		}
		return;
	}
	if (bFloorChangeLoading)
	{
		return;
	}

	ProcessHiddenBuildQueue();

	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	UpdateMarkDetection(Pawn, DeltaTime);
	FIntPoint Coord;
	if (!Pawn || !WorldToCell(Pawn->GetActorLocation(), Coord))
	{
		return;
	}

	const FDungeonCell* Cell = Layout.FindCell(Coord);
	if (Cell && Cell->IsActive() && (!bHasPlayerCell || Coord != PlayerCell))
	{
		HandleCellEntered(Coord);
	}

	TickStagedUnlock();
	UpdateCombatLock(Pawn);

	// 적이 없는 칸(또는 전투가 끝난 칸)은 들어간 순간 열린다(미개방 칸 봉쇄).
	if (bHasPlayerCell && !bCombatLocked && !PendingEnemies.Contains(PlayerCell))
	{
		OpenCell(PlayerCell);
	}
}

// ============================================================================
// 전투 잠금
// ============================================================================

void UDungeonSubsys::UpdateCombatLock(const APawn* Pawn)
{
	if (!Definition || !Definition->bLockCellsDuringCombat)
	{
		return;
	}

	if (bCombatLocked)
	{
		FEnemyEncounterKey Key;
		Key.FloorIndex = CurrentFloor;
		Key.Coord = LockedCell;
		const UEnemyEncounterSubsys* Encounter = GetWorld()->GetSubsystem<UEnemyEncounterSubsys>();
		if (!Encounter || Encounter->GetAliveCount(Key) <= 0)
		{
			UnlockCombatCell();
		}
		return;
	}

	if (!Pawn || !bHasPlayerCell || !PendingEnemies.Contains(PlayerCell) || Definition->CellSize <= 0.f)
	{
		return;
	}

	// 칸 중심 = 정수 격자 좌표. 네 변에서 모두 LockInsetDistance 이상 안쪽이어야 잠근다.
	FVector2D GridPosition;
	if (!WorldToGridPosition(Pawn->GetActorLocation(), GridPosition))
	{
		return;
	}
	const double Limit = 0.5 - FMath::Clamp(Definition->LockInsetDistance / Definition->CellSize, 0.0, 0.5);
	const FVector2D FromCenter = GridPosition - FVector2D(PlayerCell.X, PlayerCell.Y);
	if (FMath::Abs(FromCenter.X) <= Limit && FMath::Abs(FromCenter.Y) <= Limit)
	{
		LockCombatCell(PlayerCell);
	}
}

void UDungeonSubsys::LockCombatCell(const FIntPoint& Coord)
{
	RA_PROFILE_SCOPE(RA_LockCombatCell);
	TArray<FDungeonPlacement> Enemies;
	if (!PendingEnemies.RemoveAndCopyValue(Coord, Enemies))
	{
		return;
	}

	bCombatLocked = true;
	LockedCell = Coord;

	if (const FDungeonCell* Cell = Layout.FindCell(Coord))
	{
		for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West })
		{
			if (Cell->GetEdge(Dir) == EDungeonEdge::Passage && !SealDoors.Contains(MakeEdgeKey(Coord, Dir)))
			{
				SpawnLockDoor(Coord, Dir);
			}
		}
	}

	int32 SpawnedCount = 0;
	for (const FDungeonPlacement& Placement : Enemies)
	{
		SpawnedCount += SpawnPlacement(Placement) ? 1 : 0;
	}

	RA_PROFILE_MARK(TEXT("RA CombatLock %d,%d spawned %d"), Coord.X, Coord.Y, SpawnedCount);
	UE_LOG(LogDungeon, Log, TEXT("전투 잠금: 칸 (%d,%d) 문 %d개, 적 %d/%d 스폰"), Coord.X, Coord.Y, LockDoors.Num(), SpawnedCount, Enemies.Num());
	OnCombatLockChanged.Broadcast(Coord, true);
	// 스폰된 적이 없으면 다음 틱에 살아 있는 적 0으로 바로 풀린다.
}

bool UDungeonSubsys::GetNextPendingCombatCell(FIntPoint& OutCoord) const
{
	if (PendingEnemies.IsEmpty())
	{
		return false;
	}
	if (Layout.bHasBoss && PendingEnemies.Contains(Layout.BossCoord))
	{
		OutCoord = Layout.BossCoord;
		return true;
	}
	FIntPoint From = Layout.EntranceCoord;
	GetPlayerCell(From);
	int32 Best = MAX_int32;
	for (const TPair<FIntPoint, TArray<FDungeonPlacement>>& Pair : PendingEnemies)
	{
		const int32 Distance = FMath::Abs(Pair.Key.X - From.X) + FMath::Abs(Pair.Key.Y - From.Y);
		if (Distance < Best)
		{
			Best = Distance;
			OutCoord = Pair.Key;
		}
	}
	return true;
}

void UDungeonSubsys::UnlockCombatCell()
{
	RA_PROFILE_SCOPE(RA_UnlockCombatCell);
	RA_PROFILE_MARK(TEXT("RA CombatUnlock"));
	if (!bCombatLocked)
	{
		return;
	}

	const FIntPoint Coord = LockedCell;
	bCombatLocked = false;
	RunFloorStates.FindOrAdd(CurrentFloor).ClearedCells.Add(Coord);
	LockedCell = FIntPoint(INDEX_NONE, INDEX_NONE);

	if (!Definition || !Definition->bStaggerCombatUnlock)
	{
		OpenLockDoors();
		OpenCell(Coord);
		FinishUnlockRewards(Coord);
		return;
	}

	// 1단계(이 프레임): 문은 닫아 둔 채 새로 이웃이 될 칸을 보이게 한다. 닫힌 문 뒤라 화면에는 바뀐 것이 없다.
	if (Definition->bSealUnopenedCells && !IsCellOpened(Coord))
	{
		RunFloorStates.FindOrAdd(CurrentFloor).OpenedCells.Add(Coord);
		UE_LOG(LogDungeon, Log, TEXT("칸 열림 (%d,%d)"), Coord.X, Coord.Y);
		UpdateModuleStreaming();
	}
	StagedUnlockCell = Coord;
	StagedUnlockStep = 2;
}

void UDungeonSubsys::PreRevealLockedNeighbor()
{
	if (!bCombatLocked || !bOnDemandModules || !Definition || !Definition->bPreRevealDuringCombat || !Definition->bSealUnopenedCells)
	{
		return;
	}
	TArray<FIntPoint> Neighbors;
	GetConnectedNeighbors(LockedCell, Neighbors);
	for (const FIntPoint& Neighbor : Neighbors)
	{
		if (!IsCellVisible(Neighbor))
		{
			// 잠금 문·봉쇄 문이 닫혀 있어 화면에는 보이지 않는다. 한 틱에 한 칸만.
			RA_PROFILE_SCOPE(RA_PreRevealCell);
			BuildCell(Neighbor, true);
			return;
		}
	}
}

void UDungeonSubsys::TickStagedUnlock()
{
	PreRevealLockedNeighbor();
	if (StagedUnlockStep == 2)
	{
		// 2단계: 잠금 문과 봉쇄 문을 연다
		RA_PROFILE_SCOPE(RA_UnlockOpenDoors);
		OpenLockDoors();
		RefreshSealDoors();
		StagedUnlockStep = 3;
	}
	else if (StagedUnlockStep == 3)
	{
		// 3단계: 전투가 끝난 칸의 발견물·표식을 놓는다
		RA_PROFILE_SCOPE(RA_UnlockRewards);
		StagedUnlockStep = 0;
		FinishUnlockRewards(StagedUnlockCell);
		StagedUnlockCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	}
}

void UDungeonSubsys::OpenLockDoors()
{
	for (AActor* Door : LockDoors)
	{
		if (ADungeonDoorAct* DungeonDoor = Cast<ADungeonDoorAct>(Door))
		{
			DungeonDoor->OpenDoor();
		}
		else if (IsValid(Door))
		{
			UObjectPoolSubsys::ReleaseOrDestroy(Door);
		}
	}
	LockDoors.Reset();
}

void UDungeonSubsys::FinishUnlockRewards(const FIntPoint& Coord)
{
	// 전투가 끝난 칸의 발견물(룬 성소 등)을 이제 놓는다.
	TArray<FDungeonPlacement> Rewards;
	if (PendingRewards.RemoveAndCopyValue(Coord, Rewards))
	{
		for (const FDungeonPlacement& Placement : Rewards)
		{
			SpawnLayoutPlacement(Placement);
		}
	}
	UE_LOG(LogDungeon, Log, TEXT("전투 잠금 해제: 칸 (%d,%d), 발견물 %d개 등장"), Coord.X, Coord.Y, Rewards.Num());
	SpawnBossReturnPointIfCleared();
	OnCombatLockChanged.Broadcast(Coord, false);
}

void UDungeonSubsys::SpawnLockDoor(const FIntPoint& Coord, EDungeonDir Dir)
{
	if (AActor* Door = SpawnEdgeDoor(Coord, Dir))
	{
		LockDoors.Add(Door);
	}
}

AActor* UDungeonSubsys::SpawnEdgeDoor(const FIntPoint& Coord, EDungeonDir Dir)
{
	UClass* DoorClass = Definition && !Definition->DoorClass.IsNull() ? Definition->DoorClass.LoadSynchronous() : nullptr;
	if (!DoorClass)
	{
		DoorClass = ADungeonDoorAct::StaticClass();
	}

	// 금 간 벽과 같은 자리: 경계 중앙, 액터 +X가 이웃 칸 쪽(남·서도 같은 축이라 회전은 북·동과 같다).
	const FIntPoint Next = Coord + FDungeonLayout::DirOffset(Dir);
	const FVector Location = (CellToWorld(Coord) + CellToWorld(Next)) * 0.5f;
	const bool bAlongX = Dir == EDungeonDir::North || Dir == EDungeonDir::South;
	const FRotator Rotation = GridOrigin.Rotator() + FRotator(0.f, bAlongX ? 0.f : 90.f, 0.f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AActor* Door = SpawnOrAcquire(GetWorld(), DoorClass, FTransform(Rotation, Location), SpawnParams))
	{
		if (ADungeonDoorAct* DungeonDoor = Cast<ADungeonDoorAct>(Door))
		{
			DungeonDoor->InitializeDoor(Coord, Dir);
		}
		SpawnedActors.Add(Door);
		return Door;
	}
	return nullptr;
}

void UDungeonSubsys::ResetCombatLock()
{
	// 문 액터는 DestroySpawnedActors가 지운다(SpawnedActors에 함께 들어 있다).
	const bool bWasLocked = bCombatLocked;
	const FIntPoint Coord = LockedCell;
	PendingEnemies.Reset();
	PendingRewards.Reset();
	SealDoors.Reset();
	LockDoors.Reset();
	bCombatLocked = false;
	LockedCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	StagedUnlockStep = 0;
	StagedUnlockCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	if (bWasLocked)
	{
		OnCombatLockChanged.Broadcast(Coord, false);
	}
}

void UDungeonSubsys::HandleCellEntered(const FIntPoint& Coord)
{
	FDungeonFloorRecord* FloorRecord = GetCurrentFloorRecordMutable();
	const bool bAlreadyVisited = FloorRecord && FloorRecord->IsVisited(Coord);
	if (FloorRecord && !bAlreadyVisited)
	{
		FloorRecord->VisitedCells.Add(Coord);
	}
	PlayerCell = Coord;
	bHasPlayerCell = true;
	// 필요할 때 짓기: 플레이어가 선 칸은 언제나 지어져 있어야 한다(안전장치).
	if (bOnDemandModules && !IsCellVisible(Coord))
	{
		UpdateModuleStreaming();
	}

	UE_LOG(LogDungeon, Verbose, TEXT("칸 진입 (%d,%d) 첫 방문=%d"), Coord.X, Coord.Y, !bAlreadyVisited);
	OnCellEntered.Broadcast(Coord, !bAlreadyVisited);

	// 룬 최초 발동 훅 OnRoomEnter (README 8.1)
	const FDungeonCell* Cell = Layout.FindCell(Coord);
	const FIntVector RoomKey(Coord.X, Coord.Y, CurrentFloor);
	if (Cell && Cell->bIsRoom && (!RunEnteredRooms.Contains(RoomKey) || Definition->bRoomEnterOnRevisit))
	{
		RunEnteredRooms.Add(RoomKey);
		if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			FGameplayEventData Payload;
			Payload.Instigator = Pawn;
			Payload.Target = Pawn;
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Pawn, RATags::Event_Rune_RoomEnter, Payload);
			UE_LOG(LogDungeon, Log, TEXT("룬 훅 RoomEnter: 칸 (%d,%d)"), Coord.X, Coord.Y);
		}
	}
}

TStatId UDungeonSubsys::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDungeonSubsys, STATGROUP_Tickables);
}

void UDungeonSubsys::Deinitialize()
{
	Modules.Reset();
	SpawnedActors.Reset();
	Layout = FDungeonLayout();
	Super::Deinitialize();
}

bool UDungeonSubsys::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UDungeonSubsys::BuildDungeonWithMap(UDungeonDefinitionDA* InDefinition, const FDungeonMapRecord& CarriedRecord, int32 InRunSeed, const FTransform& Origin)
{
	return BuildDungeonInternal(InDefinition, CarriedRecord.MapSeed, InRunSeed, Origin, &CarriedRecord);
}

void UDungeonSubsys::NotifyPlacementUsed(AActor* PlacedActor)
{
	const int32* PlacementIndex = SpawnedPlacementIndices.Find(PlacedActor);
	if (!PlacementIndex)
	{
		return;
	}
	RunFloorStates.FindOrAdd(CurrentFloor).UsedPlacements.Add(*PlacementIndex);
	UE_LOG(LogDungeon, Log, TEXT("발견물 사용 기록: %d층 배치 %d"), CurrentFloor + 1, *PlacementIndex);
}

void UDungeonSubsys::UpdateMarkDetection(const APawn* Pawn, float DeltaTime)
{
	MarkDetectTimer -= DeltaTime;
	if (MarkDetectTimer > 0.f || !Pawn)
	{
		return;
	}
	MarkDetectTimer = MarkDetectInterval;

	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
	bool bFound = false;
	const float Radius = ASC ? ASC->GetGameplayAttributeValue(UStatAttrSet::GetMarkDetectRadiusAttribute(), bFound) : 0.f;
	const FDungeonFloorRecord* Record = FindFloorRecord(CurrentFloor);
	if (!bFound || Radius <= 0.f || !Record)
	{
		return;
	}

	const FVector PawnLocation = Pawn->GetActorLocation();
	TArray<FIntPoint> Detected;
	for (const FDungeonCell& Cell : Layout.Cells)
	{
		if (!Cell.IsActive() || Cell.MarkRowName.IsNone())
		{
			continue;
		}
		const FIntPoint Coord = Cell.Coord;
		if (Record->IsSurveyed(Coord) || Record->IsVisited(Coord) || Record->IsRevealed(Coord))
		{
			continue;
		}
		if (FVector::Dist2D(CellToWorld(Coord), PawnLocation) <= Radius)
		{
			Detected.Add(Coord);
		}
	}
	if (Detected.Num() > 0 && RevealCells(Detected) > 0)
	{
		UE_LOG(LogDungeon, Log, TEXT("표식 탐지: %d칸 (반경 %.0f)"), Detected.Num(), Radius);
	}
}

// ============================================================================
// 미개방 칸 봉쇄 (2026-12-03 사용자 결정)
// ============================================================================

FIntVector UDungeonSubsys::MakeEdgeKey(const FIntPoint& Coord, EDungeonDir Dir)
{
	switch (Dir)
	{
	case EDungeonDir::North: return FIntVector(Coord.X, Coord.Y, 0);
	case EDungeonDir::East: return FIntVector(Coord.X, Coord.Y, 1);
	case EDungeonDir::South: return FIntVector(Coord.X - 1, Coord.Y, 0);
	case EDungeonDir::West: return FIntVector(Coord.X, Coord.Y - 1, 1);
	default: return FIntVector(Coord.X, Coord.Y, 0);
	}
}

bool UDungeonSubsys::IsCellOpened(const FIntPoint& Coord) const
{
	const FFloorRunState* State = RunFloorStates.Find(CurrentFloor);
	return State && State->OpenedCells.Contains(Coord);
}

void UDungeonSubsys::OpenCell(const FIntPoint& Coord)
{
	if (!Definition || !Definition->bSealUnopenedCells || IsCellOpened(Coord))
	{
		return;
	}
	RunFloorStates.FindOrAdd(CurrentFloor).OpenedCells.Add(Coord);
	UE_LOG(LogDungeon, Log, TEXT("칸 열림 (%d,%d)"), Coord.X, Coord.Y);
	// 봉쇄 문이 열리기 전에 새로 이웃이 된 칸을 먼저 세운다(같은 틱).
	UpdateModuleStreaming();
	RefreshSealDoors();
}

void UDungeonSubsys::RefreshSealDoors()
{
	RA_PROFILE_SCOPE(RA_RefreshSealDoors);
	if (!Definition || !Definition->bSealUnopenedCells || !GetWorld())
	{
		return;
	}

	TSet<FIntVector> Wanted;
	for (const FDungeonCell& Cell : Layout.Cells)
	{
		if (!Cell.IsActive())
		{
			continue;
		}
		// 북·동 변만 보면 경계 하나를 한 번씩 본다.
		for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East })
		{
			const FIntPoint Next = Cell.Coord + FDungeonLayout::DirOffset(Dir);
			const FDungeonCell* NextCell = Layout.FindCell(Next);
			if (Cell.GetEdge(Dir) != EDungeonEdge::Passage || !NextCell || !NextCell->IsActive())
			{
				continue;
			}
			// 필요할 때 짓기: 양쪽 다 보이지 않는 경계(짓지 않은 칸 사이)에는 문을 두지 않는다. 보이게 될 때 다시 맞춘다.
			if (!IsCellOpened(Cell.Coord) && !IsCellOpened(Next)
				&& (!bOnDemandModules || IsCellVisible(Cell.Coord) || IsCellVisible(Next)))
			{
				Wanted.Add(MakeEdgeKey(Cell.Coord, Dir));
			}
		}
	}

	// 더 이상 막지 않을 문은 연다.
	for (auto It = SealDoors.CreateIterator(); It; ++It)
	{
		if (Wanted.Contains(It.Key()))
		{
			continue;
		}
		if (ADungeonDoorAct* DungeonDoor = Cast<ADungeonDoorAct>(It.Value().Get()))
		{
			DungeonDoor->OpenDoor();
		}
		else if (AActor* Door = It.Value().Get())
		{
			UObjectPoolSubsys::ReleaseOrDestroy(Door);
		}
		It.RemoveCurrent();
	}

	// 새로 막을 경계에 문을 놓는다.
	for (const FIntVector& Key : Wanted)
	{
		if (SealDoors.Contains(Key))
		{
			continue;
		}
		if (AActor* Door = SpawnEdgeDoor(FIntPoint(Key.X, Key.Y), Key.Z == 0 ? EDungeonDir::North : EDungeonDir::East))
		{
			SealDoors.Add(Key, Door);
		}
	}
}

// ============================================================================
// 칸 모듈 필요할 때 짓기 (2026-12-07 사용자 결정, M3-4)
// ============================================================================

bool UDungeonSubsys::IsCellVisible(const FIntPoint& Coord) const
{
	if (!bOnDemandModules)
	{
		return true;
	}
	const bool* bVisible = BuiltCells.Find(Coord);
	return bVisible && *bVisible;
}

void UDungeonSubsys::GetConnectedNeighbors(const FIntPoint& Coord, TArray<FIntPoint>& OutNeighbors) const
{
	OutNeighbors.Reset();
	const FDungeonCell* Cell = Layout.FindCell(Coord);
	if (!Cell || !Cell->IsActive())
	{
		return;
	}
	for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West })
	{
		const EDungeonEdge Edge = Cell->GetEdge(Dir);
		if (Edge != EDungeonEdge::Passage && Edge != EDungeonEdge::CrackedWall)
		{
			continue;
		}
		const FIntPoint Next = Coord + FDungeonLayout::DirOffset(Dir);
		const FDungeonCell* NextCell = Layout.FindCell(Next);
		if (NextCell && NextCell->IsActive())
		{
			OutNeighbors.Add(Next);
		}
	}
}

void UDungeonSubsys::UpdateModuleStreaming()
{
	RA_PROFILE_SCOPE(RA_UpdateModuleStreaming);
	if (!bOnDemandModules || !Definition || !GetWorld())
	{
		return;
	}

	// 보일 칸 = 기준 칸(열린 칸 + 도착 칸) + 통로·금 간 벽으로 이어진 이웃. 그 너머는 봉쇄 문이 닫혀 있어 보이지 않는다.
	TSet<FIntPoint> Anchors;
	if (const FFloorRunState* State = RunFloorStates.Find(CurrentFloor))
	{
		Anchors.Append(State->OpenedCells);
	}
	if (Layout.IsInside(ArrivalCell))
	{
		Anchors.Add(ArrivalCell);
	}

	TSet<FIntPoint> Visible;
	TArray<FIntPoint> Neighbors;
	for (const FIntPoint& Anchor : Anchors)
	{
		const FDungeonCell* Cell = Layout.FindCell(Anchor);
		if (!Cell || !Cell->IsActive())
		{
			continue;
		}
		Visible.Add(Anchor);
		GetConnectedNeighbors(Anchor, Neighbors);
		Visible.Append(Neighbors);
	}
	// 플레이어가 선 칸은 그 칸만(이웃은 그 칸이 열릴 때)
	if (bHasPlayerCell && Layout.IsInside(PlayerCell))
	{
		Visible.Add(PlayerCell);
	}

	for (const FIntPoint& Coord : Visible)
	{
		BuildCell(Coord, true);
	}

	// 그 바깥 ModulePrebuildDepth 단계는 숨긴 채 미리 짓는다(Tick에서 나눠서).
	TSet<FIntPoint> Seen = Visible;
	TArray<FIntPoint> Frontier = Visible.Array();
	for (int32 Depth = 0; Depth < Definition->ModulePrebuildDepth && Frontier.Num() > 0; ++Depth)
	{
		TArray<FIntPoint> NextFrontier;
		for (const FIntPoint& Coord : Frontier)
		{
			GetConnectedNeighbors(Coord, Neighbors);
			for (const FIntPoint& Next : Neighbors)
			{
				if (Seen.Contains(Next))
				{
					continue;
				}
				Seen.Add(Next);
				NextFrontier.Add(Next);
				if (!BuiltCells.Contains(Next))
				{
					HiddenBuildQueue.AddUnique(Next);
				}
			}
		}
		Frontier = MoveTemp(NextFrontier);
	}
}

void UDungeonSubsys::BuildCell(const FIntPoint& Coord, bool bVisible)
{
	RA_PROFILE_SCOPE(RA_BuildCell);
	if (bool* bWasVisible = BuiltCells.Find(Coord))
	{
		if (bVisible && !*bWasVisible)
		{
			SetCellVisible(Coord);
		}
		return;
	}

	const FDungeonCell* Cell = Layout.FindCell(Coord);
	UWorld* World = GetWorld();
	if (!Definition || !World || !Cell || !Cell->IsActive())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* CrackedWallClass = Definition->CrackedWallClass.IsNull() ? nullptr : Definition->CrackedWallClass.LoadSynchronous();

	BuiltCells.Add(Coord, bVisible);
	TArray<TWeakObjectPtr<AActor>> NewActors;

	if (ADungeonModuleAct* Module = SpawnCellModule(World, *Definition, *Cell, GridOrigin, SpawnParams, !CrackedWallClass))
	{
		Modules.Add(Module);
		NewActors.Add(Module);
	}

	TArray<AActor*> Fixtures;
	SpawnCellFixtures(World, *Definition, Layout, Coord, GridOrigin, SpawnParams, Fixtures);
	for (AActor* Fixture : Fixtures)
	{
		SpawnedActors.Add(Fixture);
		NewActors.Add(Fixture);
	}

	// 금 간 벽: 경계 하나에 하나. 이웃 칸이 먼저 지었으면 이미 있다.
	if (CrackedWallClass)
	{
		for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West })
		{
			if (Cell->GetEdge(Dir) != EDungeonEdge::CrackedWall)
			{
				continue;
			}
			const FIntPoint Next = Coord + FDungeonLayout::DirOffset(Dir);
			const FDungeonCell* NextCell = Layout.FindCell(Next);
			const FIntVector Key = MakeEdgeKey(Coord, Dir);
			if (!NextCell || !NextCell->IsActive() || EdgeWalls.Contains(Key))
			{
				continue;
			}
			AActor* Wall = SpawnCrackedWall(World, CrackedWallClass, *Definition, FIntPoint(Key.X, Key.Y), Key.Z == 0 ? EDungeonDir::North : EDungeonDir::East,
				GridOrigin, SpawnParams);
			if (Wall)
			{
				SpawnedActors.Add(Wall);
				EdgeWalls.Add(Key, Wall);
				Wall->SetActorHiddenInGame(!IsCellVisible(Coord) && !IsCellVisible(Next));
			}
		}
	}

	// 이 칸에 대기 중인 발견물·표식(적 없는 칸)
	TArray<FDungeonPlacement> Placements;
	if (DeferredPlacements.RemoveAndCopyValue(Coord, Placements))
	{
		for (const FDungeonPlacement& Placement : Placements)
		{
			if (AActor* Spawned = SpawnLayoutPlacement(Placement))
			{
				NewActors.Add(Spawned);
			}
		}
	}

	if (!bVisible)
	{
		for (const TWeakObjectPtr<AActor>& Actor : NewActors)
		{
			if (Actor.IsValid())
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
	}
	CellActors.FindOrAdd(Coord).Append(NewActors);
	UE_LOG(LogDungeon, Log, TEXT("칸 짓기 (%d,%d) %s, 지은 칸 %d개"), Coord.X, Coord.Y, bVisible ? TEXT("보임") : TEXT("미리(숨김)"), BuiltCells.Num());
}

void UDungeonSubsys::SetCellVisible(const FIntPoint& Coord)
{
	bool* bVisible = BuiltCells.Find(Coord);
	if (!bVisible || *bVisible)
	{
		return;
	}
	*bVisible = true;

	const UObjectPoolSubsys* Pool = GetWorld() ? GetWorld()->GetSubsystem<UObjectPoolSubsys>() : nullptr;
	if (const TArray<TWeakObjectPtr<AActor>>* Actors = CellActors.Find(Coord))
	{
		for (const TWeakObjectPtr<AActor>& Actor : *Actors)
		{
			// 이미 풀로 돌아간 액터(열린 문 등)는 건드리지 않는다
			if (Actor.IsValid() && !(Pool && Pool->IsInPool(Actor.Get())))
			{
				Actor->SetActorHiddenInGame(false);
			}
		}
	}
	for (const EDungeonDir Dir : { EDungeonDir::North, EDungeonDir::East, EDungeonDir::South, EDungeonDir::West })
	{
		if (const TWeakObjectPtr<AActor>* Wall = EdgeWalls.Find(MakeEdgeKey(Coord, Dir)))
		{
			if (Wall->IsValid() && !(Pool && Pool->IsInPool(Wall->Get())))
			{
				(*Wall)->SetActorHiddenInGame(false);
			}
		}
	}
	UE_LOG(LogDungeon, Log, TEXT("칸 보이기 (%d,%d)"), Coord.X, Coord.Y);
}

void UDungeonSubsys::ProcessHiddenBuildQueue()
{
	RA_PROFILE_SCOPE(RA_ProcessHiddenBuildQueue);
	if (!bOnDemandModules || !Definition || HiddenBuildQueue.IsEmpty())
	{
		return;
	}
	int32 Budget = Definition->HiddenModuleSpawnsPerTick > 0 ? Definition->HiddenModuleSpawnsPerTick : MAX_int32;
	while (Budget > 0 && HiddenBuildQueue.Num() > 0)
	{
		const FIntPoint Coord = HiddenBuildQueue[0];
		HiddenBuildQueue.RemoveAt(0);
		if (BuiltCells.Contains(Coord))
		{
			continue;
		}
		BuildCell(Coord, false);
		--Budget;
	}
}
