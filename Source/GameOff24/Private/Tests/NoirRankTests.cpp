// Automation tests for level ranks (pure logic).
// Run: UnrealEditor-Cmd.exe GameOff24.uproject -ExecCmds="Automation RunTests NoirRunner.Rank;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "NoirRankTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirRankLadderTest, "NoirRunner.Rank.Ladder",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirRankLadderTest::RunTest(const FString& Parameters)
{
	FNoirRankTargets T;
	T.S = 40.f; T.A = 50.f; T.B = 60.f; T.C = 80.f;

	TestEqual(TEXT("Exactly S time is S"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 40.f).Rank), static_cast<int32>(ENoirRank::S));
	TestEqual(TEXT("Sub-ms over S still S"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 40.0004f).Rank), static_cast<int32>(ENoirRank::S));
	TestEqual(TEXT("40.001 is A"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 40.001f).Rank), static_cast<int32>(ENoirRank::A));
	TestEqual(TEXT("45 is A"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 45.f).Rank), static_cast<int32>(ENoirRank::A));
	TestEqual(TEXT("59 is B"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 59.f).Rank), static_cast<int32>(ENoirRank::B));
	TestEqual(TEXT("80 is C"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 80.f).Rank), static_cast<int32>(ENoirRank::C));
	TestEqual(TEXT("81 is D"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 81.f).Rank), static_cast<int32>(ENoirRank::D));

	const FNoirRankResult A = UNoirRankLibrary::ComputeRank(T, 42.5f);
	TestEqual(TEXT("Next after A is S"), static_cast<int32>(A.NextRank), static_cast<int32>(ENoirRank::S));
	TestTrue(TEXT("2.5 s to S"), FMath::IsNearlyEqual(A.SecondsToNextRank, 2.5f, 0.001f));
	TestEqual(TEXT("S has no next"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 30.f).NextRank), static_cast<int32>(ENoirRank::None));
	TestEqual(TEXT("D's next is C"), static_cast<int32>(UNoirRankLibrary::ComputeRank(T, 100.f).NextRank), static_cast<int32>(ENoirRank::C));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirRankTargetsTest, "NoirRunner.Rank.Targets",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirRankTargetsTest::RunTest(const FString& Parameters)
{
	FNoirRankTargets OnlyS;
	OnlyS.S = 40.f;
	const FNoirRankTargets R = OnlyS.Resolved();
	TestEqual(TEXT("A from S"), R.A, 50.f);
	TestEqual(TEXT("B from S"), R.B, 60.f);
	TestEqual(TEXT("C from S"), R.C, 80.f);

	FNoirRankTargets Backwards;
	Backwards.S = 40.f; Backwards.A = 30.f; Backwards.B = 20.f; Backwards.C = 10.f;
	const FNoirRankTargets O = Backwards.Resolved();
	TestTrue(TEXT("Ladder kept in order"), O.S <= O.A && O.A <= O.B && O.B <= O.C);

	TestEqual(TEXT("Unset targets give no rank"), static_cast<int32>(UNoirRankLibrary::ComputeRank(FNoirRankTargets(), 10.f).Rank), static_cast<int32>(ENoirRank::None));
	TestEqual(TEXT("Zero time gives no rank"), static_cast<int32>(UNoirRankLibrary::ComputeRank(OnlyS, 0.f).Rank), static_cast<int32>(ENoirRank::None));
	return true;
}

#endif
