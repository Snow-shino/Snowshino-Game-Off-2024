# HUD

## Demo playtest

Taylor requested the local best on the results page. The completion widget reads UNoirLeaderboardSubsystem after the run is submitted, displays the fastest time beside rank and hides the row if no time is stored. Check the first clear and a slower retry offline, including controller navigation and the existing case stamp.

PASS L_CaseTest 19/19. The results screen retained 0:07.833 after a 0:14.014 cold case. [Screenshots](https://drive.google.com/file/d/15lIQ8gIMeEdNKpDObdQ6wTx4cGZGhhF8/view?usp=drivesdk).

## Case results, 2026-12-31

Taylor requested a stronger Case Closed presentation. Astra's design uses a red ink stamp over a black case file, with the verdict and story opposite the time and rank. UNoirLevelCompleteWidget in Source/GameOff24/Private/NoirWidgets.cpp reads FNoirLevelResult, UNoirCaseData and UNoirRankLibrary. Next, retry and menu retain their actions. The compact HUD verdict stays outside the reticle.

Use the existing /Game/assets/gui/T_UI_MenuHoverSplatter through UNoirGameSettings, with a solid ink fallback. Keep the killer and penalty explicit for cold cases. Hide empty clue and story rows. A room without a case reads ROOM CLEAR. Verify closed and cold results in L_CaseTest and a normal clear at 1280×720, including the stamp, readable story, full time, rank and visible buttons.

Win64 editor build PASS. L_CaseTest PIE PASS 18/18 and L_RunTest PIE PASS 13/13. The first capture showed the story touching the divider. The revised layout fits the full lead and all three buttons at 1280×720. [Final results](https://drive.google.com/file/d/14baO76wudgyxewPyF0J6Xyoz3Sxo5YrL/view?usp=drivesdk). Hand play and other resolutions NOT RUN.

## Status and evidence
Existing widgets. HUD appears in all 11 levels in 5.8 (time, enemy count, ammo, menu button; 2026-12-03 smoke test). Not bound to the new player.

## Owner and contract
Presentation only. Widgets read from the owners ([ARCHITECTURE.md](../ARCHITECTURE.md)) and request actions; they never own the timer, ammo, cards, enemy count or clues.

## Files and assets
`/Game/BPS/Widgets/`: `WBP_Hud`, `WBP_Timer`, `WBP_EnemyCount`, `AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`, `WBP_ClueHUD`, `WBP_StartLevel`, `WBP_TutorialPickups`, `BP_TutorialSlide`, `TBP_SlideTut`.

## Required validation
MVFS first ([AGENT_PROTOCOL.md](../AGENT_PROTOCOL.md#minimum-viable-feature-specification-mvfs)). PIE screenshot at 1280×720 with each state: cigar only, card held with ammo, burning, out of ammo.

## Open issues
- `AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay` read `CBP_Player`; rebind to `UNoirCardComponent` events (`OnCardsChanged`, `OnAttack`, `OnBurnStarted/Finished`).

## Hit vignette (MVFS, Taylor 2026-12-05: "sides pulsing red toon vignette")
- **Owner:** `UNoirDamageVignetteWidget` (`Source/GameOff24/*/NoirDamageVignette.*`), presentation only; reads `ANoirCharacter::Health` (`OnHealthChanged`). Added by `ANoirPlayerController` (`DamageVignetteClass`) under the HUD (Z -1).
- **Goal:** on a hit, red ink bands throb on the left and right screen edges, then fade; a faint wounded tint stays as hits run out; on the last hit it beats like a heart; full on death.
- **Look:** drawn in UMG so it stays red over the B&W cel pass. Ink made in code (no assets): three flat red bands that reach in at the corners, a wobbly black ink line, a halftone dot fringe. Tuning: `SideWidth`, `ThrobScale`, `HitFlashTime`, `HitPulseRate`, `WoundedOpacity`, `LastHitHeartRate`, `Tint`.
- **Acceptance:** opacity > 0.5 right after a hit, fades but stays > 0 when wounded, pulses with 1 hit left; HUD text stays readable. Test `Tools/Tests/noir_health_pie_test.py`, screenshots `Saved/Tests/health/`.

## Log
### 2026-12-04: pillar created; widgets not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
