// Automation tests for the case rules that don't need a level (Docs/Features/cases.md).

#include "Misc/AutomationTest.h"
#include "NoirCaseComponent.h"
#include "NoirCaseData.h"
#include "NoirGameSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirCaseHintTest, "NoirRunner.Case.HintClearsMostSuspects",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirCaseHintTest::RunTest(const FString& Parameters)
{
	// 0 = killer {horns, hooves}; 1 = {horns, wings}; 2 = {tail, hooves}; 3 = {tail, wings}
	const FName Horns("horns"), Hooves("hooves"), Wings("wings"), Tail("tail");
	const TArray<TArray<FName>> Traits = { {Horns, Hooves}, {Horns, Wings}, {Tail, Hooves}, {Tail, Wings} };
	FRandomStream Random(7);
	FName Pick;

	// Both killer traits clear two of the three innocents; either is fine.
	int32 Cleared = NoirCase::PickHintTrait(Traits, 0, { false, false, false, false }, {}, Random, Pick);
	TestEqual(TEXT("First clue clears two"), Cleared, 2);
	TestTrue(TEXT("Pick is one of the killer's traits"), Pick == Horns || Pick == Hooves);

	// After "horns" (2 and 3 cleared), "hooves" clears suspect 1.
	Cleared = NoirCase::PickHintTrait(Traits, 0, { false, false, true, true }, { Horns }, Random, Pick);
	TestTrue(TEXT("Second clue is the other trait"), Pick == Hooves);
	TestEqual(TEXT("Second clue clears the last innocent"), Cleared, 1);

	// Nothing left to reveal.
	Cleared = NoirCase::PickHintTrait(Traits, 0, { false, true, true, true }, { Horns, Hooves }, Random, Pick);
	TestEqual(TEXT("No trait left"), Cleared, (int32)INDEX_NONE);
	TestTrue(TEXT("No trait name"), Pick.IsNone());

	// Never reveals a trait the killer doesn't have.
	for (int32 i = 0; i < 20; ++i)
	{
		NoirCase::PickHintTrait(Traits, 3, { false, false, false, false }, {}, Random, Pick);
		TestTrue(TEXT("Killer 3 hint is tail or wings"), Pick == Tail || Pick == Wings);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirCaseAssetsTest, "NoirRunner.Case.ListedCasesAreSolvable",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirCaseAssetsTest::RunTest(const FString& Parameters)
{
	// Every listed case loads, has 2+ suspects with known traits, and every suspect could be told apart
	// from every other by some trait (otherwise some killers could never be singled out by clues).
	for (const TSoftObjectPtr<UNoirCaseData>& Entry : UNoirGameSettings::Get()->Cases)
	{
		const UNoirCaseData* Case = Entry.LoadSynchronous();
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *Entry.ToString()), Case))
		{
			continue;
		}
		TestTrue(*FString::Printf(TEXT("%s has a level id"), *Case->GetName()), !Case->LevelId.IsNone());
		TestTrue(*FString::Printf(TEXT("%s has 2+ suspects"), *Case->GetName()), Case->Suspects.Num() >= 2);
		for (const FNoirCaseSuspect& A : Case->Suspects)
		{
			for (const FName& T : A.Traits)
			{
				TestNotNull(*FString::Printf(TEXT("%s: %s trait %s exists"), *Case->GetName(), *A.Id.ToString(), *T.ToString()), Case->FindTrait(T));
			}
			for (const FNoirCaseSuspect& B : Case->Suspects)
			{
				if (&A == &B) continue;
				const bool bDistinct = A.Traits.ContainsByPredicate([&B](const FName& T) { return !B.Traits.Contains(T); });
				TestTrue(*FString::Printf(TEXT("%s: a clue can point at %s over %s"), *Case->GetName(), *A.Id.ToString(), *B.Id.ToString()), bDistinct);
			}
		}
	}
	return true;
}

#endif
