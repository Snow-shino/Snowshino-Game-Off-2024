# Player movement

## Status and evidence
New C++ player: source present, compiled, automation tested and scripted-PIE verified in `L_MoveTest` (2026-12-03). **Not feel-tested by hand.** Not used in any real level yet. Full detail: [PLAYER_CONTROLLER.md](../PLAYER_CONTROLLER.md).

## Owner and contract
- `UNoirMovementComponent` owns slide, wall run / wall jump, the slope-jump boost and landing momentum grace. All tuning values are under **Noir** on the Character Movement component of `BP_NoirPlayer`.
- `ANoirCharacter` owns input binding, coyote jump, the camera (speed FOV, wall-run tilt) and the `Hands` / `HotHands` flipbooks.
- Strafe snap (Taylor, 2026-12-05: "make left and right acceleration faster and apply to slide too so we can dodge bullets"): `UNoirMovementComponent::ApplyStrafe` adds sideways-only acceleration on the pawn's right axis after normal movement, on foot (`StrafeAcceleration` 12000, to `StrafeSpeed` 900), sliding (`StrafeSlideAcceleration` 9000, to `StrafeSlideSpeed` 850) and in the air (`StrafeAirAcceleration` 6000). It never slows forward speed or cuts sideways speed above the target (wall jumps). Off switch `bStrafeBoost`. All under **Noir|Strafe**.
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
