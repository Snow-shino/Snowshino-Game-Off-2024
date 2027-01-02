# Game systems in C++ (run flow, enemies, clues, UI)

**Decision (Taylor, 2026-12-05):** "redo all the systems in a clean way in C++", working autonomously; Steam leaderboard ready (separate thread, PR #10). Old Blueprint systems stay until each level is switched and verified (same rule as the player, 2026-12-03).

## Status

| Piece | State | Evidence |
|---|---|---|
| Source | written 2026-12-05 | branch `claude/project-thread-mvcp0v` |
| Compile (GameOff24Editor Win64) | **PASS** 2026-12-05, 0 warnings (after renaming the controller's `RestartLevel` to `RestartRun`: `APlayerController` already has a `RestartLevel` UFUNCTION) | `Build.bat` exit 0 |
| Automation `NoirRunner.*` | **PASS** 2026-12-05, 6/6 (3 movement + `Run.Health`, `Run.LevelIdIsMapShortName`, `Run.TimeFormat`) | `Saved/Tests/automation.log`, exit code 0 |
| Editor assets (`Tools/Setup/noir_systems_setup.py`) | **PASS** 2026-12-05: all 8 assets created; enemy sprite scale 0.36 copied from `CBP_Enemy`; `L_RunTest` spots on the floor in open ground (enemies x -1200/-600, finish x -200, start x -4000); the old `CBP_Enemy`s of `L_MoveTest` removed from the copy | `<userdir>/Saved/ClaudeScripts/setup_out.txt` |
| Blueprint compile (`-run=CompileAllBlueprints`) | **PASS** 2026-12-05: 0 errors, 0 warnings (exit 1 is the known GameFeatureData message) | `Saved/Tests/compile_bp.log` |
| PIE `Tools/Tests/noir_run_pie_test.py` in `L_RunTest` | **PASS** 2026-12-05, 13/13: game mode, waiting to start, enemies registered, timer runs, finish locked until clear, enemy shoots, revolver kills all 3, clue, pause holds the timer, level complete (5.4 s, clues 1/1), `OnLevelCompleted` fired once, death → reload, main menu opens. Re-run PASS 13/13 after the HUD polish (0c784db): counter reads "Enemies 2 / 3", stale message gone, no black hand on the complete screen | `run_results.json`, `run_out.txt`, screenshots `01..10` + `contact_sheet.png` (1280×720 with UI) in `Saved/ClaudeTransfer/run_flow/` of the main checkout |

| Real levels (`noir_migrate_level.py` + `noir_level_pie_test.py`) | **PASS** 2026-12-05: all 10 game levels (`L_0-0`…`L_1-5`) switched; each 10/10 in PIE (start, every enemy killed with the revolver, clues, finish, `OnLevelCompleted`). Per-level counts in [Features/levels.md](Features/levels.md) | `<userdir>/Saved/Tests/levels/<level>/`; contact sheets on branch `claude/evidence-run-flow` |
| Standalone start (`-game`, `noir_standalone_start_test.py`) | **PASS** 2026-12-05, 2/2: opens on `L_MainMenu`, Play opens `L_0-0` with `BP_NoirPlayer` | `<userdir>/Saved/Tests/standalone/` |
| B&W cel merge (PR 8, `dded488`) | **PASS** 2026-12-05: merged into this branch; the 10 maps conflicted (binary), took the B&W versions and re-ran `noir_migrate_level.py`; level PIE all pass again | merge `1de91fe` |
| Tutorial tips (`ANoirTutorialTrigger`, tutorial card pickups) | **PASS** 2026-12-05: `L_0-2` slide tip 6/6 (walk in → tip shows, game paused, timer holds; Continue closes; standing run stops 1715 cm past the tip, a slide gets 6106 cm, under the low obstacle); card tips `DA_Card_Revolver` (`L_0-1`) and `DA_Card_Switchblade` (`L_1-0`) show their text | `Tools/Tests/noir_tutorial_pie_test.py`, `<userdir>/Saved/Tests/tutorial/<level>/` |
| Enemy death burst | `DA_Enemy_Gunman` `DeathEffectScale` 0.25 (2026-12-05): small puff instead of flakes across the screen; run-flow PIE still 13/13 | run-flow `05_enemy_killed.png` |

Update this table with PASS / FAIL and where the evidence (logs, screenshots) is.

Build note: while another project's editor (Ravenskeep) has Live Coding on, UBT refuses to build anything with the shared engine ("Unable to build while Live Coding is active"). Add `-NoHotReloadFromIDE` to `Build.bat`; it skips that check and only builds this project's own DLLs.

## How a run works

1. Level loads. `ANoirGameMode` (phase **WaitingToStart**) spawns the pawn from *Project Settings > Game > Noir Runner > Player Pawn Class* (`BP_NoirPlayer`). Enemies (`ANoirEnemy`) and clues (`ANoirClue`) register themselves. `ANoirPlayerController` shows the HUD and "Press any key to start".
2. Any key (not pause/restart) → `StartRun()` → **Running**; the timer counts game time (pause excluded). Enemies only fight while Running.
3. Enemies turn to face you, shoot `ANoirEnemyProjectile` after `FirstShotDelay` once they see you, then every `FireInterval`. Card attacks (`UNoirCardComponent`, ApplyDamage family) hit their capsule (it blocks Visibility).
4. Each kill → `OnEnemyCountChanged`; the last one → `OnLevelCleared`, message "Room clear. Get to the exit.", `ANoirFinishLine` opens.
5. Touching the finish before the clear → message "N still standing. Clear them first." After the clear → **Completed**: `FNoirLevelResult` (level id, time s and ms, enemies, clues) goes to `UNoirProgressSubsystem::ReportLevelCompleted` (saves finished level + clues, broadcasts `OnLevelCompleted` / `OnLevelCompletedNative`), then the game mode's `OnLevelCompleted` opens the complete screen (Next / Retry / Menu).
6. The player takes `MaxHits` hits (default 4, on `BP_NoirPlayer` under **Noir|Health**; every bullet or boss contact is one hit, whatever its damage number, with `HitInvulnerableTime` 0.6 s of grace after each hit) and the last one kills; falling out of the world always kills. A red toon vignette (`UNoirDamageVignetteWidget`) throbs on the screen sides on each hit, stays faintly as hits run out and beats on the last hit. Death → **Failed**, "Dead.", the level reloads after `RestartDelayAfterDeath` (0.8 s). **R** restarts any time; **Esc / P** pauses.

Design defaults chosen by Claude (tunable, tell Taylor): instant reload on death; ~~one-hit death~~ replaced by 4 hits (Taylor, 2026-12-05: "dont make it instadeath. have some health like 3-4 shots"); any key starts the timer; all levels unlocked (`bUnlockAllLevels`).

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
| `UNoirHUDWidget`, `UNoirStartWidget`, `UNoirLevelCompleteWidget`, `UNoirPauseWidget` (`NoirWidgets.h`); `UNoirMainMenuWidget`, `UNoirLevelEntryWidget`, `UNoirMenuButton`, `UNoirScreenWipeWidget` (`NoirMenuWidgets.h`, noir menu design in [Features/menus.md](Features/menus.md)) | screens; each builds a default layout in code; make a `WBP_` child and name widgets like the `BindWidgetOptional` properties to restyle |
| `ANoirTutorialTrigger` | tutorial tip in a level (replaces `BP_TutorialSlide`): walk in → `ANoirPlayerController::ShowTutorial` pauses the game and shows `UNoirTutorialWidget` until Continue |
| `ANoirBoss` + `UNoirBossData`, `ANoirBossArena`, `UNoirBossBarWidget` | boss fights: phases, attacks, minions, arena, bottom-of-screen health bar ([Features/bosses.md](Features/bosses.md)) |
| `UNoirTestLibrary` | test helpers only (PIE in a sized window, viewport screenshot with UI); no gameplay |

Leaderboard hook: bind `UNoirProgressSubsystem::OnLevelCompletedNative` (C++) or `OnLevelCompleted` (Blueprint). Level id = map short name (`L_1-1`). Best times belong to `UNoirLeaderboardSubsystem` (PR #10), not to this code.

## Switching a level to the new systems

1. World Settings > GameMode Override = `NoirGameMode` (the old ones use `GM_Runner`).
2. Replace `CBP_Enemy` with `BP_NoirEnemy` (set `EnemyData`), `BP_Clues` with `BP_NoirClue` (set `Clue`), `BP_FinishLine` with `BP_NoirFinishLine`, `PBP_PickupAbility` with `BP_CardPickup`, `BP_TutorialSlide` with `NoirTutorialTrigger` (set `Title`, `Body`). `Tools/Setup/noir_migrate_level.py <level>` does all of this.
3. Play it start → finish with screenshots; record it in [Features/levels.md](Features/levels.md).

## Editor setup and tests

- `Tools/Setup/noir_systems_setup.py`: creates `BP_NoirEnemy`, `DA_Enemy_Gunman`, `BP_NoirEnemyBullet`, `BP_NoirClue`, `DA_Clue_Test`, `BP_NoirFinishLine`, `L_MainMenu` and the test map `L_RunTest` (copy of `L_MoveTest` with 3 enemies, a clue and the finish). Re-runnable.
- `Tools/Tests/noir_run_pie_test.py`: scripted PIE in `L_RunTest`, screenshots `<saved>/Tests/run_flow/NN_*.png` (the saved dir follows `-userdir`). PIE opens in its own 1280×720 window and the shots include the UI, through `UNoirTestLibrary` (`StartPlayInNewWindow`, `SaveViewportWithUI`; `HighResShot` leaves UMG out). Pass the map without Git Bash path mangling (`MSYS_NO_PATHCONV=1`), or the editor opens `L_prototype`.
- Real levels: `Tools/Tests/noir_level_pie_test.py <level>` (functional, teleports), `Tools/Tests/noir_reach_pie_test.py <level>` (a simple bot walks and jumps from the start to each enemy, clue and the finish, and lists what it could not reach), `Tools/Tests/noir_tutorial_pie_test.py <level>` (tutorial tips), `Tools/Tests/noir_standalone_start_test.py` (`-game`: menu → first level).
- Setup gotcha: `duplicate_asset` of a map followed by `load_level` crashes the 5.8 editor; the script opens `L_MoveTest` and saves it as `L_RunTest` instead.
- Automation: `NoirRunner.Run.TimeFormat`, `NoirRunner.Run.LevelIdIsMapShortName` (also checks every listed level exists), `NoirRunner.Run.Health`.

## Open issues

- Complete screen shows the run time only; best time / rank come from `UNoirLeaderboardSubsystem` once PR #10 and this branch are both in.
- `GameDefaultMap` is `L_MainMenu` since 2026-12-05 (Taylor via the project chat: keep going, make the new menu the startup map). `EditorStartupMap` stays `L_prototype`.
- All 10 game levels use the new systems (2026-12-05), checked by teleporting; nobody has played them through with mouse and keyboard yet. `L_prototype` still uses the old ones.
- Clue names/descriptions are placeholders (the old clue data was empty): write them in `DA_NoirClue_<level>`.
- Taylor, 2026-12-31. Tutorial triggers and card pickups show a four-second banner while movement, combat and the timer continue. A new tip replaces the previous one. Pause dismisses the banner. Card pickups with `bShowTutorial` use `CardName` and `TutorialDesc`.
- The level PIE test's aim at an enemy occasionally misses all 6 shots (seen once in `L_1-2`, passed on re-run); it then kills the enemy by damage and reports FAIL, so a FAIL there means "look", not "broken".
- Seen in the 2026-12-05 PIE screenshots (polish, not blockers; the stale "still standing" message, the unlabelled counter and the black hand on the complete screen were fixed in 0c784db, the death burst shrunk to 0.25): the test map has no noir post-process, so it looks unlike a real level.
