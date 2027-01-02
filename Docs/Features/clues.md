# Clues

## Status and evidence
2027-01-01. Taylor requested an autonomous playable build. The old shared Chapter 0 clue position (-1030, 3170, 1830) did not follow the playable routes. A real pawn under gamepad input identified grounded points even where the editor visibility trace missed. Placed the existing pickups at these coordinates (Unreal cm).

| Map | X | Y | Z |
| --- | ---: | ---: | ---: |
| L_0-0 | -10 | 505 | 194 |
| L_0-1 | -895 | -6027 | -4836 |
| L_0-2 | -895 | 63737 | 4899 |

Standalone PASS 3/3. Forward input from spawn collected one clue per map without teleporting. Stop or jump after pickup in L_0-0, as holding forward alone takes the pawn off the edge. L_0-1 delivers its case hint before the suspects. [Before and after screenshots](https://drive.google.com/file/d/1MTeTk_xnp307advbmsjlYTHlcvvl_mUA/view). Logs under Saved/AstraQA/FerryProbe and Ferryverify.

## Owner and contract
- `ANoirClue` owns overlap on `BP_NoirClue`. The game mode owns the count and case hints. `UNoirHUDWidget` and `UNoirLevelCompleteWidget` display the results. Per-level data lives in `/Game/BPS/Clues`.

## Required validation
Collect each clue in a level with screenshots: HUD count rises; end screen lists the clues.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
