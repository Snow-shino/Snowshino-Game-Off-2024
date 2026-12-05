# Clues

## Status and evidence
Existing Blueprint system. Not inspected or tested in 5.8 beyond the level smoke test (2026-12-03).

## Owner and contract
- `BP_Clues` (`/Game/BPS/Clues/`) is the clue in the level; clue data `PDA_Clues` (primary data asset class) and `DA_Clue_*` (e.g. `DA_Clue_0_0`).
- Shown by `WBP_ClueHUD` and `WBP_ClueEndScreen`. Art in `/Game/assets/clues/` (`FB_clue`).
- `BP_Clues` casts to `CBP_Player` (2026-12-03 notes).

## Required validation
Collect each clue in a level with screenshots: HUD count rises; end screen lists the clues.

## Open issues
- Cast to `CBP_Player` breaks with the new player.
- Who stores the collected count (game mode, player or the widget) is not documented; check and record. It must not be the widget.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
