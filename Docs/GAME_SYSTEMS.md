# Game systems in C++ (run flow, enemies, clues, UI)

**Decision (Taylor, 2026-12-05):** "redo all the systems in a clean way in C++", working autonomously; Steam leaderboard ready (separate thread, PR #10). Old Blueprint systems stay until each level is switched and verified (same rule as the player, 2026-12-03).

## Status

| Piece | State | Evidence |
|---|---|---|
| Source | written 2026-12-05 | branch `claude/project-thread-mvcp0v` |
| Compile (GameOff24Editor Win64) | NOT RUN yet | — |
| Automation `NoirRunner.Run.*` | NOT RUN yet | — |
| Editor assets (`Tools/Setup/noir_systems_setup.py`) | NOT RUN yet | — |
| PIE `Tools/Tests/noir_run_pie_test.py` in `L_RunTest` | NOT RUN yet | — |

Update this table with PASS / FAIL and where the evidence (logs, screenshots) is.

## How a run works

1. Level loads. `ANoirGameMode` (phase **WaitingToStart**) spawns the pawn from *Project Settings > Game > Noir Runner > Player Pawn Class* (`BP_NoirPlayer`). Enemies (`ANoirEnemy`) and clues (`ANoirClue`) register themselves. `ANoirPlayerController` shows the HUD and "Press any key to start".
2. Any key (not pause/restart) → `StartRun()` → **Running**; the timer counts game time (pause excluded). Enemies only fight while Running.
3. Enemies turn to face you, shoot `ANoirEnemyProjectile` after `FirstShotDelay` once they see you, then every `FireInterval`. Card attacks (`UNoirCardComponent`, ApplyDamage family) hit their capsule (it blocks Visibility).
4. Each kill → `OnEnemyCountChanged`; the last one → `OnLevelCleared`, message "Room clear. Get to the exit.", `ANoirFinishLine` opens.
5. Touching the finish before the clear → message "N still standing. Clear them first." After the clear → **Completed**: `FNoirLevelResult` (level id, time s and ms, enemies, clues) goes to `UNoirProgressSubsystem::ReportLevelCompleted` (saves finished level + clues, broadcasts `OnLevelCompleted` / `OnLevelCompletedNative`), then the game mode's `OnLevelCompleted` opens the complete screen (Next / Retry / Menu).
6. Any bullet hit kills the player (`UNoirHealthComponent`, MaxHealth 1; falling out of the world too) → **Failed**, "Dead.", the level reloads after `RestartDelayAfterDeath` (0.8 s). **R** restarts any time; **Esc / P** pauses.

Design defaults chosen by Claude (tunable, tell Taylor): one-hit death with instant reload; any key starts the timer; all levels unlocked (`bUnlockAllLevels`).

## Classes (`Source/GameOff24`)

| Class | Owns |
|---|---|
| `ANoirGameMode` | phase, run time, enemies total/killed, clues this run, finish rule (`bRequireClearToFinish`), death → restart |
| `ANoirMenuGameMode` | main menu map: spectator, `ANoirMenuPlayerController` |
| `ANoirPlayerController` | which screen is up, pause, restart/pause/any-key bindings (`PauseKeys`, `RestartKeys`) |
| `UNoirProgressSubsystem` | level list, open level / next / restart / menu, save slot `NoirProgress` (finished levels, clues), `OnLevelCompleted` |
| `UNoirGameSettings` | level list, `MainMenuMap`, `PlayerPawnClass`, `bUnlockAllLevels` (Config/DefaultGame.ini) |
| `UNoirHealthComponent` | health and death for player and enemies |
| `ANoirEnemy` + `UNoirEnemyData` | spotting, shooting, death; type data (health, sight, fire rate, bullet speed/damage, flipbooks, sounds, effects) |
| `ANoirEnemyProjectile` | enemy bullet: damages pawns, ignores enemies, pops on walls |
| `ANoirFinishLine` | exit trigger; opens on clear; `OnOpenChanged` for BP polish |
| `ANoirClue` + `UNoirClueData` | clue pickup; already-found clues show faded |
| `UNoirHUDWidget`, `UNoirStartWidget`, `UNoirLevelCompleteWidget`, `UNoirPauseWidget`, `UNoirMainMenuWidget`, `UNoirLevelEntryWidget` | screens; each builds a default layout in code; make a `WBP_` child and name widgets like the `BindWidgetOptional` properties to restyle |

Leaderboard hook: bind `UNoirProgressSubsystem::OnLevelCompletedNative` (C++) or `OnLevelCompleted` (Blueprint). Level id = map short name (`L_1-1`). Best times belong to `UNoirLeaderboardSubsystem` (PR #10), not to this code.

## Switching a level to the new systems

1. World Settings > GameMode Override = `NoirGameMode` (the old ones use `GM_Runner`).
2. Replace `CBP_Enemy` with `BP_NoirEnemy` (set `EnemyData`), `BP_Clues` with `BP_NoirClue` (set `Clue`), `BP_FinishLine` with `BP_NoirFinishLine`, `PBP_PickupAbility` with `BP_CardPickup`.
3. Play it start → finish with screenshots; record it in [Features/levels.md](Features/levels.md).

## Editor setup and tests

- `Tools/Setup/noir_systems_setup.py`: creates `BP_NoirEnemy`, `DA_Enemy_Gunman`, `BP_NoirEnemyBullet`, `BP_NoirClue`, `DA_Clue_Test`, `BP_NoirFinishLine`, `L_MainMenu` and the test map `L_RunTest` (copy of `L_MoveTest` with 3 enemies, a clue and the finish). Re-runnable.
- `Tools/Tests/noir_run_pie_test.py`: scripted PIE in `L_RunTest`, screenshots `Saved/Tests/run_flow/NN_*.png`.
- Automation: `NoirRunner.Run.TimeFormat`, `NoirRunner.Run.LevelIdIsMapShortName` (also checks every listed level exists), `NoirRunner.Run.Health`.

## Open issues

- Complete screen shows the run time only; best time / rank come from `UNoirLeaderboardSubsystem` once PR #10 and this branch are both in.
- `GameDefaultMap` is still `L_prototype`; switch to `L_MainMenu` once it's verified (Taylor's call, since it changes what the build opens to).
- No real level uses the new systems yet.
