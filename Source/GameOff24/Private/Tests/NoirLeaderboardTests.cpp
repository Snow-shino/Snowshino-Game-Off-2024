// Automation tests for the leaderboard's pure logic (no Steam needed).
// Run: UnrealEditor-Cmd.exe GameOff24.uproject -ExecCmds="Automation RunTests NoirRunner.Leaderboard;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "NoirLeaderboardTypes.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirLeaderboardTimeTest, "NoirRunner.Leaderboard.TimeConversion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirLeaderboardTimeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("1.2345 s -> 1235 ms (rounded)"), UNoirLeaderboardLibrary::SecondsToMs(1.2345f), 1235);
	TestEqual(TEXT("0 s -> 0"), UNoirLeaderboardLibrary::SecondsToMs(0.f), 0);
	TestEqual(TEXT("Negative -> 0"), UNoirLeaderboardLibrary::SecondsToMs(-3.f), 0);
	TestEqual(TEXT("NaN -> 0"), UNoirLeaderboardLibrary::SecondsToMs(std::numeric_limits<float>::quiet_NaN()), 0);

	TestEqual(TEXT("Format 9 s"), UNoirLeaderboardLibrary::FormatRunTime(9.f), FString(TEXT("0:09.000")));
	TestEqual(TEXT("Format 65.25 s"), UNoirLeaderboardLibrary::FormatRunTime(65.25f), FString(TEXT("1:05.250")));
	TestEqual(TEXT("Format 61 min"), UNoirLeaderboardLibrary::FormatRunTime(3660.f), FString(TEXT("61:00.000")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirLeaderboardBestTest, "NoirRunner.Leaderboard.BestTimeRule",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirLeaderboardBestTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("First time is a best"), UNoirLeaderboardLibrary::IsBetterTime(30000, 0));
	TestTrue(TEXT("Faster is better"), UNoirLeaderboardLibrary::IsBetterTime(29999, 30000));
	TestFalse(TEXT("Equal is not better"), UNoirLeaderboardLibrary::IsBetterTime(30000, 30000));
	TestFalse(TEXT("Slower is not better"), UNoirLeaderboardLibrary::IsBetterTime(30001, 30000));
	TestFalse(TEXT("Zero time never counts"), UNoirLeaderboardLibrary::IsBetterTime(0, 30000));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirLeaderboardLevelIdTest, "NoirRunner.Leaderboard.LevelIdAndBoardName",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirLeaderboardLevelIdTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Object path"), UNoirLeaderboardLibrary::LevelIdFromMapName(TEXT("/Game/Levels/Ch1/L_1-1.L_1-1")), FName(TEXT("L_1-1")));
	TestEqual(TEXT("Plain name"), UNoirLeaderboardLibrary::LevelIdFromMapName(TEXT("L_0-2")), FName(TEXT("L_0-2")));
	TestEqual(TEXT("PIE prefix stripped"), UNoirLeaderboardLibrary::LevelIdFromMapName(TEXT("UEDPIE_0_L_1-3")), FName(TEXT("L_1-3")));
	TestEqual(TEXT("Empty"), UNoirLeaderboardLibrary::LevelIdFromMapName(TEXT("")), FName(NAME_None));
	TestEqual(TEXT("Board name"), UNoirLeaderboardLibrary::MakeBoardName(TEXT("NoirRunner_"), FName(TEXT("L_1-1"))), FString(TEXT("NoirRunner_L_1-1")));
	return true;
}

#endif
