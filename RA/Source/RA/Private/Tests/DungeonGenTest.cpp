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
	for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
	{
		FDungeonLayout First;
		FDungeonLayout Second;
		if (!UDungeonSubsys::GenerateLayout(*Definition, Seed, First) || !UDungeonSubsys::GenerateLayout(*Definition, Seed, Second))
		{
			AddError(FString::Printf(TEXT("MapSeed %d: 지형 생성 실패"), Seed));
			++Failures;
			continue;
		}

		// 같은 MapSeed면 같은 지형·표식
		if (First.ToSignatureString() != Second.ToSignatureString())
		{
			AddError(FString::Printf(TEXT("MapSeed %d: 같은 시드인데 지형이 다르다"), Seed));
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
				AddError(FString::Printf(TEXT("MapSeed %d: 표식 %s 중복"), Seed, *Mark.RowName.ToString()));
				++Failures;
			}
		}
	}

	// 테스트 레벨(Lvl_Test_DungeonGrid 등)에서 쓰는 시드의 지형 요약. Play 로그의 CRC와 비교할 수 있다.
	for (const int32 Seed : { 12345 })
	{
		FDungeonLayout Layout;
		if (UDungeonSubsys::GenerateLayout(*Definition, Seed, Layout))
		{
			AddInfo(UDungeonSubsys::DescribeLayout(Layout));
			AddInfo(Layout.ToAsciiString());
		}
	}

	AddInfo(FString::Printf(TEXT("MapSeed 1~%d 확인, 실패 %d"), SeedCount, Failures));
	return Failures == 0;
}

#endif // WITH_DEV_AUTOMATION_TESTS
