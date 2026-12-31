# HUD

## Status and evidence
Health PIE PASS 12/12 on 2026-12-31. Hit opacity 0.54, wounded 0.11, last-hit pulse 0.25–0.39. See [merged checks](../TESTING.md).

## Owner and contract
`ANoirPlayerController` displays `UNoirHUDWidget` and `UNoirDamageVignetteWidget`. The HUD reads `ANoirGameMode` and `UNoirCardComponent`.

## Legacy files and assets
`/Game/BPS/Widgets/`: `WBP_Hud`, `WBP_Timer`, `WBP_EnemyCount`, `AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`, `WBP_ClueHUD`, `WBP_StartLevel`, `WBP_TutorialPickups`, `BP_TutorialSlide`, `TBP_SlideTut`.

## Required validation
MVFS first ([AGENT_PROTOCOL.md](../AGENT_PROTOCOL.md#minimum-viable-feature-specification-mvfs)). PIE screenshot at 1280×720 with each state: cigar only, card held with ammo, burning, out of ammo.

## Open issues
Check legibility at speed by hand.

## Hit vignette (MVFS, Taylor 2026-12-05: "sides pulsing red toon vignette")
- **Owner:** `UNoirDamageVignetteWidget` (`Source/GameOff24/*/NoirDamageVignette.*`), presentation only; reads `ANoirCharacter::Health` (`OnHealthChanged`). Added by `ANoirPlayerController` (`DamageVignetteClass`) under the HUD (Z -1).
- **Goal:** on a hit, red ink bands throb on the left and right screen edges, then fade; a faint wounded tint stays as hits run out; on the last hit it beats like a heart; full on death.
- **Look:** drawn in UMG so it stays red over the B&W cel pass. Ink made in code (no assets): three flat red bands that reach in at the corners, a wobbly black ink line, a halftone dot fringe. Tuning: `SideWidth`, `ThrobScale`, `HitFlashTime`, `HitPulseRate`, `WoundedOpacity`, `LastHitHeartRate`, `Tint`.
- **Acceptance:** opacity > 0.5 right after a hit, fades but stays > 0 when wounded, pulses with 1 hit left; HUD text stays readable. Test `Tools/Tests/noir_health_pie_test.py`, screenshots `Saved/Tests/health/`.

## Log
### 2026-12-04: pillar created; widgets not opened (Claude)
### 2026-12-05: C++ replacement written (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). Legacy assets remain pending reference checks.
