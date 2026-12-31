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
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $uproject -nosound -run=CompileAllBlueprints -unattended -nullrhi

# Automation tests (NoirRunner.*)
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $uproject -nosound "-ExecCmds=Automation RunTests NoirRunner; Quit" -unattended -nullrhi -nosplash "-abslog=E:\GAMEDEV\NoirRunner\Saved\Tests\automation.log"

# Scripted PIE test in a separate editor (own user dir so it doesn't touch Taylor's open editor)
& "$engine\Binaries\Win64\UnrealEditor.exe" $uproject -nosound /Game/Levels/Test/L_MoveTest -userdir=E:\GAMEDEV\NoirRunner\Saved\Tests\UserDir "-ExecCmds=py E:/GAMEDEV/NoirRunner/Tools/Tests/noir_player_pie_test.py"

# Run a Python file in the editor that is already open
python Tools\Invoke-UnrealPython.py path\to\script.py
```

Notes:
- Use `-ExecCmds="py <file>"` for PIE scripts, not `-ExecutePythonScript`: the latter quits the editor right after the script registers its tick.
- Read the Blueprint error and failed-load counts alongside the exit code. The old GameFeatureData error was fixed on 2026-12-04.
- [Tools/Invoke-UnrealPython.py](../Tools/Invoke-UnrealPython.py) needs Python remote execution, which `Config/DefaultEngine.ini` turns on (`[/Script/PythonScriptPlugin.PythonScriptPluginSettings] bRemoteExecution=True`, added 2026-12-04). It takes effect the next time the editor starts.
- Editor Python runs actor functions under the editor script guard. For anything that must happen during gameplay ticks, drive it from a `register_slate_post_tick_callback` like the PIE test does.

## Existing tests

| Test | Kind | What it covers | Last result |
|---|---|---|---|
| `NoirRunner.Movement.SlopeJumpKeepsUphillSpeed` | C++ automation (`Source/GameOff24/Private/Tests/NoirMovementTests.cpp`) | Jumping while running up a steep ramp keeps the uphill speed (the "no air on ramps" bug) | PASS 2026-12-03 |
| `NoirRunner.Movement.WallRunSurface` | C++ automation | Which surfaces allow a wall run | PASS 2026-12-03 |
| `Tools/Tests/noir_player_pie_test.py` | Scripted PIE in `L_MoveTest` | Spawn, walk speed, jump height on flat/30/40/44° ramps (and with the slope fix off), slide, wall run, wall jump, coyote jump, revolver ammo → burn → cigar, each card ability burning its card. Screenshots to `Saved/ClaudeTransfer/screens/` | 16/16 PASS 2026-12-03 |
| `Tools/Tests/noir_health_pie_test.py` | Scripted PIE in `L_RunTest` | Enemy bullet = 1 hit, hit grace, `MaxHits` hits to die, hit vignette on/fade/heartbeat, strafe from standing, left-right flip and strafing in a slide vs. boost off. Screenshots `Saved/Tests/health/` | PASS 12/12 2026-12-31, see below |
| Level smoke test | PIE, all 11 levels, 30 s with no input | Each level loads and runs; HUD shows | 11/11 PASS 2026-12-03, contact sheet `Saved/UpgradeTest/contact_sheet.png` |
| Packaged Win64 Shipping | `RunUAT BuildCookRun` | Whole game cooks and packages | **FAIL** 2026-12-03, exit 25 (see below); log `Saved/UpgradeTest/package.log` |

Hand play and feel remain NOT RUN. See the merged checks below for the native HUD and run flow.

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

- **Packaging:** the 2026-12-03 failure was addressed by the GameFeatureData entry in `Config/DefaultGame.ini`. A fresh merged Win64 package is pending.
- MCP port 8002 answered a read-only `list_toolsets` call during PIE on 2026-12-31. The gameplay checks and rebuild used Unreal Python.
- Legacy Blueprint casts apply to the old systems. The configured levels use `NoirGameMode` and `BP_NoirPlayer`.

## 2026-12-31 merged verification (Astra)

Windows, UE 5.8, `main` at `2710c0d` before the test fixes and map rebuild. Isolated runs used `-nosound`. Local evidence is in `Saved/AstraQA/<run>/Saved/Tests/` and `Saved/AstraQA/<run>.log`.

| Check | Result |
|---|---|
| GameOff24Editor Win64 Development | PASS, UBT exit 0 |
| NoirRunner automation | PASS 18/18, `automation.log`, exit 0 |
| Health, hit vignette and strafing | Initial FAIL (missing `wait`), corrected script PASS 12/12 in `health2`. Bullet 4 → 3, grace blocked the second hit, death restored 4. |
| Run flow and weapons | PASS 13/13 and 18/18 |
| Case test and L_0-1 | PASS 18/18 and 7/7 |
| Coroner | PASS 17/17 |
| Menu and standalone | Initial menu FAIL (stale 10-level and L_0-0 expectations). Updated for 21 entries and L_T-1. PASS 6/6 and 2/2. |
| Jam levels | PASS 10/10 each, L_0-0 through L_0-3 and L_1-0 through L_1-5 |
| Rebuild | PASS 8 saves, L_T-1 through L_T-6, L_2-0 and L_5-0. The builder now protects untagged starts. |
| Other greyboxes | PASS 12/12 each for L_3-0, L_4-0 and L_6-0. |
| Rebuilt maps | PASS 10/10 each for L_T-1 through L_T-5, 12/12 each for L_T-6, L_2-0 and L_5-0. The first L_5-0 launch stalled before PIE on SDK validation. Retry passed after the other build finished. |

The pit floor and vault are visible in the rebuilt views. PIE captures were 1280×722 on this machine, standalone captures 1280×720. Scripted teleport and damage checks do not establish route quality. Hand play, a fresh package and a fresh full Blueprint compile are NOT RUN.

Private screenshots: [purgatory](https://drive.google.com/file/d/12vnhNRIy-nqbc1W_tsm7xnbR8xYH-w-a/view) · [health](https://drive.google.com/file/d/14M5oQwDM8n7z2qNAqmaaphRh3h_kFXx5/view) · [run](https://drive.google.com/file/d/1HRnm-kNnfwIq3OLucR1ZQorsRYxcuZ6S/view) · [weapons](https://drive.google.com/file/d/1ZPBKM4proooRhhvfS8gwqHpGNN7-QwKo/view) · [cases](https://drive.google.com/file/d/1S5XiBamZrWqKvvmZAQyAKvo0ezbddiC4/view) · [boss](https://drive.google.com/file/d/1YwN_XVZDOhmTjFTI79woTWhDhvGgLPCA/view) · [menu](https://drive.google.com/file/d/1wp1eUP-zCAaOO21jNpcRr_BFQ-m5e0M6/view) · [precinct-before](https://drive.google.com/file/d/1h8XXCh3mNtinOHv8ge1cTvpad5IMQen1/view) · [intake-1-4](https://drive.google.com/file/d/1-WPwrrdrhGzKoleeW67yVD1HnOWbrb9C/view) · [intake-5-6](https://drive.google.com/file/d/1KKIaaj80gM5h3JqpIlgU5_u62JurO6wU/view) · [precinct-speakeasy](https://drive.google.com/file/d/1PSqjTCm79d8UczatmoO9fcgwn3_UUC5s/view) · [chapter-0](https://drive.google.com/file/d/1qKyR_A8um7FoXksmecREMB2dfM71g8zq/view) · [chapter-1](https://drive.google.com/file/d/1ynzmzFemzGvXDb88NkhCQUmmTGaYbvWN/view)
