# Player movement

## Status and evidence
The C++ player is used in First Night and Roll Call. See the flow pass below for current test results. Full detail: [PLAYER_CONTROLLER.md](../PLAYER_CONTROLLER.md).

## Owner and contract
- `UNoirMovementComponent` owns slide, wall run / wall jump, the slope-jump boost and landing momentum grace. All tuning values are under **Noir** on the Character Movement component of `BP_NoirPlayer`.
- `ANoirCharacter` owns input binding, coyote jump, the camera (speed FOV, wall-run tilt) and the `Hands` / `HotHands` flipbooks.
- Strafe snap (Taylor, 2026-12-05): `UNoirMovementComponent::ApplyStrafe` accelerates sideways on foot (12000 cm/s² toward 900 cm/s), sliding (9000 toward 850) and in the air (6000 toward 900). The flow pass trades forward speed for sideways speed when a dodge would exceed the current speed budget. Off switch `bStrafeBoost`. All under **Noir|Strafe**.
- Events for sound, effects and HUD: `OnSlideStarted/Ended`, `OnWallRunStarted/Ended`, `OnWallJumped`.
- Design (Taylor, 2026-12-03): base moves are always available (single jump with coyote time, slide, wall run); no resource meter; double jump only comes from the Revolver card.
- The old player `CBP_Player` still drives every real level until they are switched over.

## Files and assets
- `Source/GameOff24/Public|Private/NoirCharacter.*`, `NoirMovementComponent.*`; tests `Private/Tests/NoirMovementTests.cpp`
- `/Game/BPS/Player/BP_NoirPlayer`; inputs `/Game/BPS/IA/IMC_Default`, `IA_Move`, `IA_Look`, `IA_Jump`, `IA_Crouch` (slide)
- Test level `/Game/Levels/Test/L_MoveTest`

## Required validation
Automation `NoirRunner.Movement.*`; `Tools/Tests/noir_player_pie_test.py` (screenshots of spawn, slide, wall run); by hand: run, jump up a steep ramp, slide, wall run, wall jump, coyote jump off the ledge. See [TESTING.md](../TESTING.md).

## Open issues
- Feel with mouse and keyboard not tested.
- Movement modes are not network-predicted (single-player only; fine for this game).

## Log
### 2026-12-03: C++ player built and scripted-PIE tested (Claude)
16/16 scripted PIE checks PASS. Jump clearance at 900 cm/s: flat 158 cm, 30° 165, 40° 171, 44° 174; with the slope fix off on 40°: 14 cm (the old "no air on ramps" bug). Slide 900 → 1414 cm/s; wall run holds 1.5 s; coyote jump works at 0.05 s and is refused at 0.3 s. Screenshots `Saved/ClaudeTransfer/screens/01–04`.

Taylor, 2026-12-31. Tutorial tips are four-second banners that leave movement and the clock running. Buffer jump presses up to 120 ms before landing. Aim uses a curved stick response with 90 degrees per second at full default deflection.
- Taylor, 2027-01-01. Keep the 9 m/s run and fast dodge. Astra's flow pass limits sideways acceleration to the available horizontal speed, preserves boosted momentum in air and slides, and makes a released stick brake on foot. Increase wall entry reach independently of adhesion. Test first-person steering, wall entry and exit, slide, jump and braking from spawn in First Night and Roll Call.

The entry probe adds 35 cm to the existing 45 cm beyond the capsule. Wall adhesion still checks the original distance. While attached, the wall normal determines travel, so camera aim can change independently. The left stick uses a radial response. Landing grace applies only while input is held. Air and slide steering preserve horizontal speed when steering into the direction of travel.

Win64 editor build PASS. NoirRunner automation PASS 18/18. First Night standalone controller script PASS at 60 fps. The runner stopped within 0.35 s of releasing forward, continued through the tutorial, slid under the beams, and reached the exit in 8.22 s. Peak sampled speed was 20 m/s. Hand play and physical controller feel NOT RUN. See [greybox levels](greybox-levels.md) for route evidence.
