// Automation tests for Noir Runner movement.
// Run: Session Frontend > Automation > "NoirRunner", or
// UnrealEditor-Cmd.exe GameOff24.uproject -ExecCmds="Automation RunTests NoirRunner;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "NoirMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NoirTests
{
	// Floor normal of a ramp that rises toward +X at the given angle.
	static FVector RampNormal(float Degrees)
	{
		const float Rad = FMath::DegreesToRadians(Degrees);
		return FVector(-FMath::Sin(Rad), 0.f, FMath::Cos(Rad));
	}
}

// Regression: running up something steep and jumping used to give almost no air,
// because the jump ignored the uphill speed and the ramp caught you straight away.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirSlopeJumpTest, "NoirRunner.Movement.SlopeJumpKeepsUphillSpeed",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirSlopeJumpTest::RunTest(const FString& Parameters)
{
	using namespace NoirTests;
	const FVector RunUphill(1000.f, 0.f, 0.f);
	const FVector RunDownhill(-1000.f, 0.f, 0.f);
	const FVector RunAcross(0.f, 1000.f, 0.f);

	TestEqual(TEXT("Flat ground adds nothing"), UNoirMovementComponent::ComputeSlopeJumpBonus(RunUphill, FVector::UpVector), 0.f);
	TestEqual(TEXT("Downhill adds nothing"), UNoirMovementComponent::ComputeSlopeJumpBonus(RunDownhill, RampNormal(30.f)), 0.f);
	TestTrue(TEXT("Running across a slope adds ~nothing"),
		FMath::IsNearlyZero(UNoirMovementComponent::ComputeSlopeJumpBonus(RunAcross, RampNormal(30.f)), 1.f));

	for (const float Angle : {15.f, 30.f, 40.f, 44.f})
	{
		const float Expected = 1000.f * FMath::Tan(FMath::DegreesToRadians(Angle));
		const float Bonus = UNoirMovementComponent::ComputeSlopeJumpBonus(RunUphill, RampNormal(Angle));
		TestTrue(FString::Printf(TEXT("Uphill %.0f deg keeps the uphill speed (expected %.0f, got %.0f)"), Angle, Expected, Bonus),
			FMath::IsNearlyEqual(Bonus, Expected, 1.f));
	}

	// Steeper ramp, same run speed => more boost (the steep case is the one that used to fail).
	TestTrue(TEXT("Steeper ramps give a bigger boost"),
		UNoirMovementComponent::ComputeSlopeJumpBonus(RunUphill, RampNormal(40.f))
		> UNoirMovementComponent::ComputeSlopeJumpBonus(RunUphill, RampNormal(20.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirWallSurfaceTest, "NoirRunner.Movement.WallRunSurface",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirWallSurfaceTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Vertical wall is runnable"), UNoirMovementComponent::IsWallRunSurface(FVector(1.f, 0.f, 0.f), 0.3f));
	TestTrue(TEXT("Slightly leaning wall is runnable"), UNoirMovementComponent::IsWallRunSurface(FVector(0.97f, 0.f, 0.2f).GetSafeNormal(), 0.3f));
	TestFalse(TEXT("Floor is not a wall"), UNoirMovementComponent::IsWallRunSurface(FVector::UpVector, 0.3f));
	TestFalse(TEXT("Ceiling is not a wall"), UNoirMovementComponent::IsWallRunSurface(-FVector::UpVector, 0.3f));
	TestFalse(TEXT("A 45 degree ramp is not a wall"), UNoirMovementComponent::IsWallRunSurface(NoirTests::RampNormal(45.f), 0.3f));
	return true;
}

// Taylor: jump farther and higher when moving fast.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirSpeedJumpTest, "NoirRunner.Movement.SpeedJumpScalesWithSpeed",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirSpeedJumpTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Standing still: no bonus"), UNoirMovementComponent::ComputeSpeedJumpAlpha(0.f, 700.f, 1600.f), 0.f);
	TestEqual(TEXT("At the start speed: no bonus"), UNoirMovementComponent::ComputeSpeedJumpAlpha(700.f, 700.f, 1600.f), 0.f);
	TestTrue(TEXT("Halfway: half bonus"), FMath::IsNearlyEqual(UNoirMovementComponent::ComputeSpeedJumpAlpha(1150.f, 700.f, 1600.f), 0.5f, 0.001f));
	TestEqual(TEXT("At full speed: full bonus"), UNoirMovementComponent::ComputeSpeedJumpAlpha(1600.f, 700.f, 1600.f), 1.f);
	TestEqual(TEXT("Faster than full: capped"), UNoirMovementComponent::ComputeSpeedJumpAlpha(3000.f, 700.f, 1600.f), 1.f);
	TestTrue(TEXT("Faster always means at least as much bonus"),
		UNoirMovementComponent::ComputeSpeedJumpAlpha(1400.f, 700.f, 1600.f) > UNoirMovementComponent::ComputeSpeedJumpAlpha(900.f, 700.f, 1600.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirStrafeTest, "NoirRunner.Movement.StrafeSnap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirStrafeTest::RunTest(const FString& Parameters)
{
	using M = UNoirMovementComponent;
	TestEqual(TEXT("No input: untouched"), M::ComputeStrafeSpeed(300.f, 0.f, 900.f, 12000.f, 0.1f), 300.f);
	TestEqual(TEXT("From still: accel * dt"), M::ComputeStrafeSpeed(0.f, 1.f, 900.f, 12000.f, 0.05f), 600.f);
	TestEqual(TEXT("Caps at target"), M::ComputeStrafeSpeed(800.f, 1.f, 900.f, 12000.f, 0.05f), 900.f);
	TestEqual(TEXT("Left works too"), M::ComputeStrafeSpeed(0.f, -1.f, 900.f, 12000.f, 0.05f), -600.f);
	TestEqual(TEXT("Never cuts faster sideways speed (wall jump)"), M::ComputeStrafeSpeed(1500.f, 1.f, 900.f, 12000.f, 0.05f), 1500.f);
	// A full left-to-right flip (-900 -> +900) at 12000 cm/s2 takes 0.15 s.
	float Side = -900.f;
	for (int32 i = 0; i < 9; ++i) { Side = M::ComputeStrafeSpeed(Side, 1.f, 900.f, 12000.f, 1.f / 60.f); }
	TestTrue(TEXT("Flip reaches +900 in 0.15 s"), FMath::IsNearlyEqual(Side, 900.f, 1.f));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
