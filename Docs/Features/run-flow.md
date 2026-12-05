# Run flow: game mode, timer, enemy count, finish, leaderboard

## Status and evidence
Existing Blueprint system. 2026-12-03: all 11 levels load in 5.8 and show the HUD (time 0, enemy count) — smoke test PASS, `Saved/UpgradeTest/contact_sheet.png`. A run start → finish has not been played in 5.8. Leaderboard service not identified.

## Owner and contract
- `GM_Runner` (`/Game/BPS/GM_Runner`, the global game mode) owns the run: timer, enemy count / level clear, end of level. `PC_Player` is the player controller.
- `BP_FinishLine` (`/Game/BPS/Goal/`) ends the level; level names in `DT_LevelName`, leaderboard structure `St_Leaderboard`.
- Widgets read the timer and counts; they never own them.
- `GM_NoirTest` (`/Game/Levels/Test/`) is a child of `GM_Runner` that spawns `BP_NoirPlayer`.

## Files and assets
`/Game/BPS/GM_Runner`, `/Game/BPS/PC_Player`, `/Game/BPS/BPFL_Runner`, `/Game/BPS/Goal/*`, `/Game/Levels/E_Levels`, `/Game/Levels/Test/GM_NoirTest`.

## Required validation
Play one level start → finish with screenshots: timer runs, enemy count falls, finish refused until cleared (if that's the rule), timer stops, level-complete screen and leaderboard.

## Open issues
- `GM_Runner` and `BP_Clues` cast to `CBP_Player`; with `BP_NoirPlayer` the clue HUD and end-of-level stop fail. Needs moving to the new player or an interface before a real level switches.
- Which online service the leaderboard uses is unknown.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
