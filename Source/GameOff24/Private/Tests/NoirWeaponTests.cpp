// Automation tests for how weapon cards move you (Taylor, 2026-12-05).
// Run: UnrealEditor-Cmd.exe GameOff24.uproject -ExecCmds="Automation RunTests NoirRunner;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "NoirCardComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NoirWeaponTests
{
	static FNoirAttackMovement TommyGun()
	{
		FNoirAttackMovement M;
		M.AirRecoilSpeed = 90.f;
		M.GroundRecoilSpeed = 0.f;
		M.RecoilMaxHorizontalSpeed = 2000.f;
		M.BackwardFireLift = 70.f;
		M.MaxLiftSpeed = 300.f;
		M.HoverMaxFallSpeed = 120.f;
		return M;
	}
}

// Tommy gun: in the air the recoil pushes you away from where you aim; on the ground it doesn't.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirRecoilTest, "NoirRunner.Weapons.TommyGunRecoil",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirRecoilTest::RunTest(const FString& Parameters)
{
	const FNoirAttackMovement M = NoirWeaponTests::TommyGun();
	const FVector Forward(1.f, 0.f, 0.f);
	const FVector Running(900.f, 0.f, 0.f);

	TestEqual(TEXT("Ground: running and shooting forward is unchanged"),
		UNoirCardComponent::ComputeRecoilVelocity(Running, Forward, M, false), Running);

	const FVector AirFwd = UNoirCardComponent::ComputeRecoilVelocity(Running, Forward, M, true);
	TestTrue(TEXT("Air, shooting forward: pushed backward"), AirFwd.X < Running.X);
	TestTrue(TEXT("Air, shooting forward: no lift (you're not shooting behind you)"), FMath::IsNearlyEqual(AirFwd.Z, 0.f, 0.01f));

	// Flying forward, turn around and shoot behind: pushed along (further) and lifted.
	const FVector AirBack = UNoirCardComponent::ComputeRecoilVelocity(FVector(900.f, 0.f, -400.f), -Forward, M, true);
	TestTrue(TEXT("Shooting behind pushes you further"), AirBack.X > 900.f);
	TestTrue(TEXT("Shooting behind lifts you"), AirBack.Z > -400.f);

	// Lift caps out.
	const FVector Rising = UNoirCardComponent::ComputeRecoilVelocity(FVector(900.f, 0.f, 290.f), -Forward, M, true);
	TestTrue(TEXT("Lift stops at MaxLiftSpeed"), Rising.Z <= 300.f + 0.01f);

	// Sideways shots: push to the side, little or no lift.
	const FVector Side = UNoirCardComponent::ComputeRecoilVelocity(FVector(900.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), M, true);
	TestTrue(TEXT("Shooting right pushes you left"), Side.Y < 0.f);
	TestTrue(TEXT("Shooting sideways gives no lift"), FMath::IsNearlyEqual(Side.Z, 0.f, 0.01f));

	// Cap: recoil doesn't push past the cap, but doesn't brake a faster player either.
	const FVector Fast(2500.f, 0.f, 0.f);
	const FVector FastBack = UNoirCardComponent::ComputeRecoilVelocity(Fast, -Forward, M, true);
	TestTrue(TEXT("Already faster than the cap: not slowed"), FastBack.Size2D() >= Fast.Size2D() - 0.5);
	TestTrue(TEXT("Already faster than the cap: not sped up"), FastBack.Size2D() <= Fast.Size2D() + 0.5);

	// Aiming down in the air pushes you up (rocket-jump style).
	const FVector Down = UNoirCardComponent::ComputeRecoilVelocity(FVector::ZeroVector, FVector(0.f, 0.f, -1.f), M, true);
	TestTrue(TEXT("Shooting straight down pushes you up"), Down.Z > 0.f);
	return true;
}

// Brass knuckles: each punch is a little dash forward that never slows you down.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirLungeTest, "NoirRunner.Weapons.PunchLunge",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirLungeTest::RunTest(const FString& Parameters)
{
	FNoirAttackMovement M;
	M.LungeSpeed = 1100.f;
	M.LungeMaxPitchZ = 0.25f;

	const FVector Still = UNoirCardComponent::ComputeLungeVelocity(FVector::ZeroVector, FVector(1.f, 0.f, 0.f), M);
	TestTrue(TEXT("Standing: lunge forward at LungeSpeed"), FMath::IsNearlyEqual(Still.X, 1100.f, 1.f));

	const FVector Fast(1600.f, 0.f, 0.f);
	TestEqual(TEXT("Already faster: unchanged"), UNoirCardComponent::ComputeLungeVelocity(Fast, FVector(1.f, 0.f, 0.f), M), Fast);

	const FVector Up = UNoirCardComponent::ComputeLungeVelocity(FVector::ZeroVector, FVector(0.f, 0.f, 1.f), M);
	TestTrue(TEXT("Looking up doesn't rocket you into the sky"), Up.Z <= 1100.f * 0.25f + 1.f);

	FNoirAttackMovement None;
	TestEqual(TEXT("No lunge set: unchanged"), UNoirCardComponent::ComputeLungeVelocity(FVector(10.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f), None), FVector(10.f, 0.f, 0.f));
	return true;
}

// Switchblade: dash where you look, but not into the sky.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoirDashDirTest, "NoirRunner.Weapons.DashDirection",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FNoirDashDirTest::RunTest(const FString& Parameters)
{
	const FVector Level = UNoirCardComponent::ComputeDashDirection(FVector(1.f, 0.f, 0.f), 0.35f);
	TestTrue(TEXT("Level look: straight ahead"), Level.Equals(FVector(1.f, 0.f, 0.f), 0.001f));

	const FVector Up = UNoirCardComponent::ComputeDashDirection(FVector(0.2f, 0.f, 1.f), 0.35f);
	TestTrue(TEXT("Looking up: Z capped"), FMath::IsNearlyEqual(Up.Z, 0.35f, 0.001f));
	TestTrue(TEXT("Direction is unit length"), FMath::IsNearlyEqual(Up.Size(), 1.f, 0.001f));
	TestTrue(TEXT("Still goes forward"), Up.X > 0.9f);
	return true;
}

#endif
