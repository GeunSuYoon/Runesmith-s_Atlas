// 던전 생성 자동화 테스트. 에디터의 Session Frontend > Automation 또는
// UnrealEditor-Cmd.exe RA.uproject -ExecCmds="Automation RunTests RA.Dungeon; Quit" -unattended -nullrhi 로 실행한다.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Data/DungeonDefinitionDA.h"
#include "Misc/Crc.h"
#include "Subsystem/DungeonSubsys.h"

namespace DungeonGenTest
{
	/** 테스트에 쓰는 던전 정의. 데이터만 읽고 고치지 않는다. */
	const TCHAR* DefinitionPath = TEXT("/Game/RA/Dungeon/OldMine/DA_Dungeon_OldMine.DA_Dungeon_OldMine");
	constexpr int32 SeedCount = 500;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonGenDeterminismTest, "RA.Dungeon.Generation.DeterministicAndUniqueMarks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonGenDeterminismTest::RunTest(const FString& Parameters)
{
	using namespace DungeonGenTest;

	const UDungeonDefinitionDA* Definition = LoadObject<UDungeonDefinitionDA>(nullptr, DefinitionPath);
	if (!TestNotNull(TEXT("던전 정의를 불러온다"), Definition))
	{
		return false;
	}

	int32 Failures = 0;
	const int32 NumFloors = Definition->GetNumFloors();
	int32 CrackedWallNearEntranceSeed = INDEX_NONE;
	for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
	for (int32 Floor = 0; Floor < NumFloors; ++Floor)
	{
		FDungeonLayout First;
		FDungeonLayout Second;
		if (!UDungeonSubsys::GenerateLayout(*Definition, Seed, Floor, First) || !UDungeonSubsys::GenerateLayout(*Definition, Seed, Floor, Second))
		{
			AddError(FString::Printf(TEXT("MapSeed %d %d층: 지형 생성 실패"), Seed, Floor + 1));
			++Failures;
			continue;
		}

		// 마지막 층이 아니면 아래층 계단 칸이 있어야 한다.
		if ((Floor < NumFloors - 1) != First.bHasExit)
		{
			AddError(FString::Printf(TEXT("MapSeed %d %d층: 아래층 계단 칸 여부가 잘못됐다"), Seed, Floor + 1));
			++Failures;
		}

		// 테스트 레벨 고르기용: 1층 입구에서 2칸 안에 금 간 벽이 붙은 첫 시드
		if (Floor == 0 && CrackedWallNearEntranceSeed == INDEX_NONE)
		{
			for (const FDungeonCell& Cell : First.Cells)
			{
				if (Cell.IsActive() && Cell.DistanceFromEntrance != INDEX_NONE && Cell.DistanceFromEntrance <= 2 && Cell.Edges.Contains(EDungeonEdge::CrackedWall))
				{
					CrackedWallNearEntranceSeed = Seed;
					break;
				}
			}
		}

		// 같은 MapSeed면 같은 지형·표식
		if (First.ToSignatureString() != Second.ToSignatureString())
		{
			AddError(FString::Printf(TEXT("MapSeed %d %d층: 같은 시드인데 지형이 다르다"), Seed, Floor + 1));
			++Failures;
		}

		// 한 지형에 같은 표식이 두 번 나오지 않는다.
		TSet<FName> Seen;
		for (const FDungeonPlacement& Mark : First.MarkPlacements)
		{
			bool bDuplicate = false;
			Seen.Add(Mark.RowName, &bDuplicate);
			if (bDuplicate)
			{
				AddError(FString::Printf(TEXT("MapSeed %d %d층: 표식 %s 중복"), Seed, Floor + 1, *Mark.RowName.ToString()));
				++Failures;
			}
		}
	}

	// 테스트 레벨(Lvl_Test_DungeonGrid 등)에서 쓰는 시드의 지형 요약. Play 로그의 CRC와 비교할 수 있다.
	for (const int32 Seed : { 12345 })
	for (int32 Floor = 0; Floor < NumFloors; ++Floor)
	{
		FDungeonLayout Layout;
		if (UDungeonSubsys::GenerateLayout(*Definition, Seed, Floor, Layout))
		{
			AddInfo(UDungeonSubsys::DescribeLayout(Layout));
			AddInfo(Layout.ToAsciiString());
		}
	}

	AddInfo(FString::Printf(TEXT("1층 입구 2칸 안에 금 간 벽이 있는 첫 MapSeed: %d"), CrackedWallNearEntranceSeed));
	AddInfo(FString::Printf(TEXT("MapSeed 1~%d × %d개 층 확인, 실패 %d"), SeedCount, NumFloors, Failures));
	return Failures == 0;
}

#endif // WITH_DEV_AUTOMATION_TESTS
