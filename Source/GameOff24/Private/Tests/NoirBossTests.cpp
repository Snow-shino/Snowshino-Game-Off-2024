// Automation tests for the boss rules that don't need a level (Docs/Features/bosses.md).

#include "Misc/AutomationTest.h"
#include "NoirBossData.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirBossPhaseIndexTest, "NoirRunner.Boss.PhaseIndexForHits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirBossPhaseIndexTest::RunTest(const FString& Parameters)
{
	TArray<FNoirBossPhase> Phases;
	Phases.AddDefaulted(3);
	Phases[0].StartsAtHealthFraction = 1.f;
	Phases[1].StartsAtHealthFraction = 0.66f;
	Phases[2].StartsAtHealthFraction = 0.33f;

	// 9 hits: 9..7 phase 0, 6..4 phase 1 (6/9 = 0.667 counts as 0.66), 3..1 phase 2.
	TestEqual(TEXT("Full health"), UNoirBossData::PhaseIndexFor(Phases, 9, 9), 0);
	TestEqual(TEXT("7/9"), UNoirBossData::PhaseIndexFor(Phases, 7, 9), 0);
	TestEqual(TEXT("6/9 enters phase 2"), UNoirBossData::PhaseIndexFor(Phases, 6, 9), 1);
	TestEqual(TEXT("4/9"), UNoirBossData::PhaseIndexFor(Phases, 4, 9), 1);
	TestEqual(TEXT("3/9 enters phase 3"), UNoirBossData::PhaseIndexFor(Phases, 3, 9), 2);
	TestEqual(TEXT("1/9"), UNoirBossData::PhaseIndexFor(Phases, 1, 9), 2);
	TestEqual(TEXT("0 hits stays in the last phase"), UNoirBossData::PhaseIndexFor(Phases, 0, 9), 2);

	TArray<FNoirBossPhase> One;
	One.AddDefaulted(1);
	TestEqual(TEXT("Single phase"), UNoirBossData::PhaseIndexFor(One, 2, 5), 0);
	TestEqual(TEXT("No phases"), UNoirBossData::PhaseIndexFor(TArray<FNoirBossPhase>(), 2, 5), (int32)INDEX_NONE);
	return true;
}

#endif
