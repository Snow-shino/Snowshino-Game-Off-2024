# Run flow: game mode, timer, enemy count, finish, leaderboard

## Status and evidence
L_RunTest PASS 13/13 on 2026-12-31. Timer, enemy count, exit, pause, death, reload and menu verified. See [merged checks](../TESTING.md).

## Owner and contract
`ANoirGameMode` owns timer, clear and finish. `ANoirFinishLine` requests completion. `ANoirPlayerController` handles screens and restart. `UNoirProgressSubsystem` records results and `UNoirLeaderboardSubsystem` owns best times.

## Legacy files and assets
`/Game/BPS/GM_Runner`, `/Game/BPS/PC_Player`, `/Game/BPS/BPFL_Runner`, `/Game/BPS/Goal/*`, `/Game/Levels/E_Levels`, `/Game/Levels/Test/GM_NoirTest`.

## Required validation
Play one level start → finish with screenshots: timer runs, enemy count falls, finish refused until cleared (if that's the rule), timer stops, level-complete screen and leaderboard.

## Open issues
Best time on the completion screen is pending.

## Log
### 2026-12-04: pillar created; graphs not opened (Claude)
### 2026-12-05: C++ replacement written (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). Legacy assets remain pending reference checks.
