# Verification gates and evidence

**Do not claim a test ran unless it actually ran.** Pure movement and card rules can be covered by C++ automation tests; Blueprint, level and feel behaviour needs Unreal and PIE. Every result is reported as **PASS / FAIL / NOT RUN** with evidence.

| Gate | Appropriate evidence |
|---|---|
| Native compile | `Build.bat GameOff24Editor Win64 Development -Project=<absolute .uproject> -WaitMutex` exit code and final compiler output |
| C++ Automation | `UnrealEditor-Cmd.exe` with `Automation RunTests NoirRunner` (below); report and exit code |
| Editor reflection | Freshly loaded classes/properties checked through MCP or editor Python after layout changes |
| Blueprint / asset | `-run=CompileAllBlueprints` result and asset read-back, not merely a saved asset |
| PIE functional | Named map, what the player did (scripted or by hand), the observed outcome, **and screenshots** |
| Feel (hands-on) | Taylor or an agent playing with mouse and keyboard; scripted runs do not count as feel tests |
| Visual | 1280×720 PIE screenshot compared with the reference; look for magenta/missing materials and clipping |
| Packaging | `RunUAT BuildCookRun` result when the task needs a build; configuration, platform and error |
| Git | Diff/status reviewed, no generated files, commit SHA and remote branch |

Documentation-only commits need Markdown/link/diff validation, not a rebuild.

## Screenshots are part of the evidence

**Taylor, 2026-12-04:** send pictures of gameplay tests.

- Every PIE test (scripted or by hand) captures a screenshot of each moment it checks: spawn, the move or pickup under test, the result. Name them `NN_what.png` (`03_slide.png`, `06_revolver_burning.png`).
- Capture at **1280×720** from inside the game view: `unreal.AutomationLibrary.take_high_res_screenshot(1280, 720, path)` in editor Python, or `HighResShot 1280x720` in the console. Never screenshot the desktop.
- Save under `Saved/Tests/<date>_<test>/` (ignored by Git; `Saved/ClaudeTransfer/screens/` and `Saved/UpgradeTest/` hold the 2026-12-03 runs).
- **Send the screenshots to Taylor with the report**, as files, a handful of the most telling ones. A contact sheet (one image with every shot, labelled) works well for many levels.
- A screenshot shows the moment; the numbers (speeds, heights, ammo) come from the script log. Report both.
- If no screenshot was captured, the visual result is NOT RUN, whatever the log says.

## Running things

Engine: `C:\Program Files\Epic Games\UE_5.8`. Project: `E:\GAMEDEV\NoirRunner\GameOff24.uproject`.

```powershell
$uproject = 'E:\GAMEDEV\NoirRunner\GameOff24.uproject'
$engine = 'C:\Program Files\Epic Games\UE_5.8\Engine'

# C++ (editor closed for header/reflection changes)
& "$engine\Build\BatchFiles\Build.bat" GameOff24Editor Win64 Development "-Project=$uproject" -WaitMutex

# Blueprint compile check, no editor window
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $uproject -run=CompileAllBlueprints -unattended -nullrhi

# Automation tests (NoirRunner.*)
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $uproject "-ExecCmds=Automation RunTests NoirRunner; Quit" -unattended -nullrhi -nosplash "-abslog=E:\GAMEDEV\NoirRunner\Saved\Tests\automation.log"

# Scripted PIE test in a separate editor (own user dir so it doesn't touch Taylor's open editor)
& "$engine\Binaries\Win64\UnrealEditor.exe" $uproject /Game/Levels/Test/L_MoveTest -userdir=E:\GAMEDEV\NoirRunner\Saved\Tests\UserDir "-ExecCmds=py E:/GAMEDEV/NoirRunner/Tools/Tests/noir_player_pie_test.py"

# Run a Python file in the editor that is already open
python Tools\Invoke-UnrealPython.py path\to\script.py
```

Notes:
- Use `-ExecCmds="py <file>"` for PIE scripts, not `-ExecutePythonScript`: the latter quits the editor right after the script registers its tick.
- `CompileAllBlueprints` exits 1 even with 0 Blueprint errors, because of the `GameFeatureData` asset-manager error below. Read the summary, not only the exit code.
- [Tools/Invoke-UnrealPython.py](../Tools/Invoke-UnrealPython.py) needs Python remote execution, which `Config/DefaultEngine.ini` turns on (`[/Script/PythonScriptPlugin.PythonScriptPluginSettings] bRemoteExecution=True`, added 2026-12-04). It takes effect the next time the editor starts.
- Editor Python runs actor functions under the editor script guard. For anything that must happen during gameplay ticks, drive it from a `register_slate_post_tick_callback` like the PIE test does.

## Existing tests

| Test | Kind | What it covers | Last result |
|---|---|---|---|
| `NoirRunner.Movement.SlopeJumpKeepsUphillSpeed` | C++ automation (`Source/GameOff24/Private/Tests/NoirMovementTests.cpp`) | Jumping while running up a steep ramp keeps the uphill speed (the "no air on ramps" bug) | PASS 2026-12-03 |
| `NoirRunner.Movement.WallRunSurface` | C++ automation | Which surfaces allow a wall run | PASS 2026-12-03 |
| `Tools/Tests/noir_player_pie_test.py` | Scripted PIE in `L_MoveTest` | Spawn, walk speed, jump height on flat/30/40/44° ramps (and with the slope fix off), slide, wall run, wall jump, coyote jump, revolver ammo → burn → cigar, each card ability burning its card. Screenshots to `Saved/ClaudeTransfer/screens/` | 16/16 PASS 2026-12-03 |
| `Tools/Tests/noir_health_pie_test.py` | Scripted PIE in `L_RunTest` | Enemy bullet = 1 hit, hit grace, `MaxHits` hits to die, hit vignette on/fade/heartbeat, strafe from standing, left-right flip and strafing in a slide vs. boost off. Screenshots `Saved/Tests/health/` | not run yet |
| Level smoke test | PIE, all 11 levels, 30 s with no input | Each level loads and runs; HUD shows | 11/11 PASS 2026-12-03, contact sheet `Saved/UpgradeTest/contact_sheet.png` |
| Packaged Win64 Shipping | `RunUAT BuildCookRun` | Whole game cooks and packages | **FAIL** 2026-12-03, exit 25 (see below); log `Saved/UpgradeTest/package.log` |

Not tested yet: playing with mouse and keyboard (feel), damage from the new player's attacks to `CBP_Enemy`, the HUD with the new player, the leaderboard, a full level run start → finish.

## Test level

`/Game/Levels/Test/L_MoveTest` (game mode `GM_NoirTest`, pawn `BP_NoirPlayer`): ramps at 15/30/40/44°, wall-run walls with a 600 cm gap plus a parallel wall, a 300 cm coyote ledge, one pickup per card and three `CBP_Enemy`. Add new movement or card test setups here rather than in real levels.

## Gameplay regression checks (before calling a level or the player "done")

By hand, with screenshots:
1. Spawn: hands show the cigar, HUD shows time 0, enemy count and ammo.
2. Run, jump (incl. up a steep ramp), slide, wall run and wall jump feel responsive.
3. Each card: pick up, attack until empty → burn → cigar; pick up again, use the ability → burn → cigar.
4. Enemies take damage and die; the enemy count goes down.
5. Clues are collected and counted.
6. The finish works only after the enemies are cleared; the timer stops; the level-complete screen and leaderboard appear.
7. Pause, restart and back to the menu work.

## Known issues

- **Packaging (2026-12-03):** the cook fails with "Asset Manager settings do not include an entry for assets of type GameFeatureData". Fix: add a `GameFeatureData` entry to `PrimaryAssetTypesToScan` in `Config/DefaultGame.ini`, or disable the plugin that pulls in GameFeatures. Not fixed yet.
- **AllToolsets** Python toolsets fail to start in the editor (2026-12-03). The MCP server itself is configured; verify one real tool call before trusting it.
- `GM_Runner`, `BP_Clues` and the HUD still cast to / read `CBP_Player`; with `BP_NoirPlayer` those parts fail. See [Features/run-flow.md](Features/run-flow.md).
