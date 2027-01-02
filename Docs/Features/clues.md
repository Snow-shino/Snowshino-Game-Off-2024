# Clues

## Status and evidence
Chapter 0 route audit, 2027-01-01. The three maps share a clue at (-1030, 3170, 1830) cm. A downward editor visibility trace found no floor within 50 m on any of them. The same trace could not confirm safe placements 2.5–7 m ahead of the starts. The placement script skipped all three maps. See Saved/AstraQA/ClueInspect/run.log and Saved/AstraQA/PlaceClues/run.log.

Next check the actual walkable surface using the player's capsule in PIE. Place evidence on the running line before the suspects in L_0-1. Verify pickup overlap and HUD count from spawn.

## Owner and contract
- `ANoirClue` owns overlap on `BP_NoirClue`. The game mode owns the count and case hints. `UNoirHUDWidget` and `UNoirLevelCompleteWidget` display the results. Per-level data lives in `/Game/BPS/Clues`.

## Required validation
Collect each clue in a level with screenshots: HUD count rises; end screen lists the clues.

## Open issues
- Cast to `CBP_Player` breaks with the new player.
- Who stores the collected count (game mode, player or the widget) is not documented; check and record. It must not be the widget.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
