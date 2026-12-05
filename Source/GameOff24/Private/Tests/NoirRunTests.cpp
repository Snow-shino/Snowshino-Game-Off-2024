// Automation tests for the run flow pieces that don't need a level.
// Run: Session Frontend > Automation > "NoirRunner", or
// UnrealEditor-Cmd.exe GameOff24.uproject -ExecCmds="Automation RunTests NoirRunner;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "NoirGameSettings.h"
#include "NoirHealthComponent.h"
#include "NoirRunTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirRunTimeFormatTest, "NoirRunner.Run.TimeFormat",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirRunTimeFormatTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Zero"), NoirRun::FormatTime(0.0), FString(TEXT("0:00.000")));
	TestEqual(TEXT("Sub-second"), NoirRun::FormatTime(0.25), FString(TEXT("0:00.250")));
	TestEqual(TEXT("Over a minute"), NoirRun::FormatTime(65.25), FString(TEXT("1:05.250")));
	TestEqual(TEXT("Rounds to ms"), NoirRun::FormatTime(12.3456), FString(TEXT("0:12.346")));
	TestEqual(TEXT("59.9996 rolls over"), NoirRun::FormatTime(59.9996), FString(TEXT("1:00.000")));
	TestEqual(TEXT("Negative = no time"), NoirRun::FormatTime(-1.0), FString(TEXT("--:--.---")));

	TestEqual(TEXT("ms rounding"), NoirRun::ToMilliseconds(12.3456), 12346);
	TestEqual(TEXT("ms of negative"), NoirRun::ToMilliseconds(-3.0), 0);
	TestEqual(TEXT("ms clamps"), NoirRun::ToMilliseconds(1.0e12), MAX_int32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirLevelIdTest, "NoirRunner.Run.LevelIdIsMapShortName",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirLevelIdTest::RunTest(const FString& Parameters)
{
	FNoirLevelInfo Info;
	Info.Map = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Levels/Ch1/L_1-1.L_1-1")));
	TestEqual(TEXT("Id is the short map name (leaderboards use the same)"), Info.GetLevelId(), FName(TEXT("L_1-1")));
	TestEqual(TEXT("Display name falls back to the id"), Info.GetDisplayName().ToString(), FString(TEXT("L_1-1")));

	// The shipped level list must point at maps that exist on disk.
	for (const FNoirLevelInfo& Level : UNoirGameSettings::Get()->Levels)
	{
		TestTrue(FString::Printf(TEXT("Level %s exists"), *Level.Map.ToString()),
			FPackageName::DoesPackageExist(Level.Map.ToSoftObjectPath().GetLongPackageName()));
	}
	TestTrue(TEXT("Level list is not empty"), UNoirGameSettings::Get()->Levels.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirHealthTest, "NoirRunner.Run.Health",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirHealthTest::RunTest(const FString& Parameters)
{
	UNoirHealthComponent* Health = NewObject<UNoirHealthComponent>();
	Health->ResetHealth(100.f);

	TestEqual(TEXT("Takes damage"), Health->ApplyHealthDamage(40.f, nullptr), 40.f);
	TestFalse(TEXT("Alive at 60"), Health->IsDead());
	TestEqual(TEXT("Overkill only takes what's left"), Health->ApplyHealthDamage(500.f, nullptr), 60.f);
	TestTrue(TEXT("Dead at 0"), Health->IsDead());
	TestEqual(TEXT("No damage once dead"), Health->ApplyHealthDamage(10.f, nullptr), 0.f);

	Health->ResetHealth(1.f);
	Health->bInvulnerable = true;
	TestEqual(TEXT("Invulnerable ignores damage"), Health->ApplyHealthDamage(10.f, nullptr), 0.f);
	Health->Kill(nullptr);
	TestTrue(TEXT("Kill works through invulnerable (falling out of the world)"), Health->IsDead());
	TestTrue(TEXT("Invulnerable flag restored"), Health->bInvulnerable);

	// Player rules: every damage event is one hit, whatever the number.
	Health->bInvulnerable = false;
	Health->bCountHits = true;
	Health->ResetHealth(4.f);
	TestEqual(TEXT("Big bullet = 1 hit"), Health->ApplyHealthDamage(100.f, nullptr), 1.f);
	TestEqual(TEXT("Tiny bullet = 1 hit"), Health->ApplyHealthDamage(0.5f, nullptr), 1.f);
	TestFalse(TEXT("Alive after 2 of 4"), Health->IsDead());
	Health->ApplyHealthDamage(100.f, nullptr);
	TestFalse(TEXT("Alive after 3 of 4"), Health->IsDead());
	Health->ApplyHealthDamage(100.f, nullptr);
	TestTrue(TEXT("Dead after 4 of 4"), Health->IsDead());
	return true;
}

#endif
