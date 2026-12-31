# Clues

## Status and evidence
L_RunTest recorded 1/1 clues. L_0-1 case PASS 7/7 with scripted pickups. See [merged checks](../TESTING.md).

## Owner and contract
`ANoirClue` reads `UNoirClueData`. `ANoirGameMode` counts pickups, `UNoirCaseComponent` applies hints and `UNoirProgressSubsystem` saves progress.

## Required validation
Collect each clue in a level with screenshots: HUD count rises; end screen lists the clues.

## Open issues
Check the shared clue position in L_0-0, L_0-1 and L_0-2 by hand.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). Legacy assets remain pending reference checks.
