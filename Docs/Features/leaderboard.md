# Leaderboard: per-level best times, Steam rankings, offline bests

Taylor (2026-12-05): "Have a leaderboard system ready for Steam. It won't be online, but you can compare with Steam players." So: no other online features, only Steam leaderboards per level, and the game works fully without Steam.

## Status and evidence

| State | Result |
|---|---|
| Source written | Yes (2026-12-05, branch `claude/project-thread-t5gakw`) |
| Compiled (`GameOff24Editor Win64 Development`) | PASS 2026-12-05 on Snows-Hub (UE 5.8, VS 2022 14.44), 0 errors, 0 warnings, commit 5c9ab76 |
| Automation tests `NoirRunner.Leaderboard.*` | PASS 3/3 (headless, 2026-12-05); movement tests still PASS 3/3 |
| Hooked to level complete | Source written: binds `UNoirProgressSubsystem::OnLevelCompletedNative` (PR #11) when that header is present (`__has_include`), so it compiles with or without it. Test merge with PR #11 (a5469e4) built and passed 9/9 `NoirRunner` tests on the PC, 2026-12-05. Merging both gives textual conflicts in `DefaultEngine.ini`, `Docs/README.md` and `GameOff24.Build.cs`: keep both sides. Until the new run flow is used, the Blueprint `GM_Runner` can call `SubmitRunTimeForCurrentLevel`. |
| Steam tested (App ID 480) | PASS 2026-12-05, Standalone `L_MoveTest` on Snows-Hub with Steam signed in: board `NoirRunner_L_MoveTest` created on first upload, `Upload 42500 ms ok (rank 1)`, Global / Around you / Friends each show `#1 Snowww 0:42.500 (you)`. Screenshots: [global](images/leaderboard/leaderboard_global.jpg), [around you](images/leaderboard/leaderboard_around_you.jpg), [friends](images/leaderboard/leaderboard_friends.jpg). Build d9a2c0e PASS, 6/6 tests PASS. |
| Leaderboard screen | `UNoirLeaderboardPanel` builds its own layout in C++ (title, Global / Around you / Friends tabs, status line, rows) when created without a WBP. A styled `WBP_` child is optional. |

## Owner and contract

- **Owner:** `UNoirLeaderboardSubsystem` (a `UGameInstanceSubsystem`, so it lives across level loads). It is the only thing that stores best times. The old Blueprint `St_Leaderboard` / `DT_LevelName` in `Content/BPS/Goal/` are the Game Off 2024 leaderboard data; retire them once the level-complete screen reads from the subsystem.
- **Input:** the run flow calls `SubmitRunTime(LevelId, TimeSeconds)` once per finished run. The subsystem never reads the timer.
- **Level id:** the map's short name, e.g. `L_1-1` (`GetCurrentLevelId`, PIE prefix stripped). Renaming a map starts a new board.
- **Local:** best time per level in save slot `NoirLeaderboard` (`UNoirLeaderboardSave`). Times not yet accepted by Steam stay in `PendingUploadMs` and are retried on start-up, after each run and before each query.
- **Steam:** one board per level, named `NoirRunner_<LevelId>` (prefix is config `BoardNamePrefix`), created on the first upload with sort **ascending**, display **time (ms)**, upload method **KeepBest**. Score = milliseconds.
- **Reading:** `QueryLeaderboard` / Blueprint node **Query Noir Leaderboard** with scope `Global` (top N), `AroundPlayer` (N above and below you) or `Friends`. Offline it returns one row: your local best, rank 0, `bOnline` false.
- **Outputs:** `OnRunSubmitted(LevelId, TimeSeconds, bNewLocalBest)`, `OnUploadFinished(LevelId, bSuccess, GlobalRank)`, `GetLocalBestTime`, `GetLastGlobalRank`, `IsOnline`.
- **UI:** `UNoirLeaderboardPanel` (`UUserWidget`). `CreateWidget` it directly for the default C++ layout, or make a `WBP_` child with a `VerticalBox` named `EntryList` and optionally a `TextBlock` named `StatusText`; call `SetScope` from three tab buttons. Override `ShowEntries` to draw styled rows. Widgets never store times.

## Files

`Source/GameOff24/Public/NoirLeaderboardTypes.h`, `NoirLeaderboardSubsystem.h`, `NoirLeaderboardSave.h`, `NoirLeaderboardQueryAction.h`, `NoirLeaderboardPanel.h`; `Private/` matching `.cpp`, `Private/NoirSteamLeaderboards.h/.cpp` (all Steam API calls), `Private/Tests/NoirLeaderboardTests.cpp`. Config: `GameOff24.uproject` (plugins `OnlineSubsystem`, `OnlineSubsystemSteam`), `Config/DefaultEngine.ini` (`[OnlineSubsystem]`, `[OnlineSubsystemSteam]`), `GameOff24.Build.cs` (`Steamworks` third-party module on Win64/Linux/Mac, define `NOIR_WITH_STEAM`).

## How Steam is reached

OnlineSubsystemSteam starts the Steam API (`SteamAPI_Init`) and pumps callbacks on its online thread. `FNoirSteamLeaderboards` calls `ISteamUserStats` directly (the OSS leaderboard interface can't do friends / around-player cleanly), and moves every result back to the game thread. If Steam isn't running, OSS Steam doesn't create its instance, `IsOnline()` is false, and everything uses the local save. **Steam doesn't start in PIE:** test with Standalone Game or a packaged build with the Steam client running and signed in.

## What Taylor must do in Steamworks (before release)

1. Pay the Steam Direct fee and create the app at partner.steamgames.com; note the **App ID**.
2. Put it in `Config/DefaultEngine.ini`: `[OnlineSubsystemSteam] SteamDevAppId=<id>`. (Until then it's 480, Valve's shared test app: boards there are public and shared with every developer, which is why ours are prefixed.)
3. Optional but tidy: in **Stats & Achievements → Leaderboards**, create one board per level named `NoirRunner_<map name>` (e.g. `NoirRunner_L_1-1`), sort **Ascending**, display **Time (milliseconds)**, *Writes: Trusted* left off. The game also creates missing boards on first upload, so this is only needed to set community visibility or names. Publish the changes.
4. Packaged builds outside Steam need a `steam_appid.txt` with the App ID next to the `.exe` (Development builds write it automatically). Shipping through Steam doesn't need it.
5. No anti-cheat: times are client-reported. If cheating shows up, enable "Writes: Trusted" and move uploads to a server, which is out of scope now.

## Dev test command

`Noir.Leaderboard.Test <seconds> [quit]` (not in Shipping, `Private/NoirLeaderboardDebug.cpp`): submits a run for the loaded level, opens the panel, screenshots each tab to `Saved/LeaderboardTest/`, logs the rows. Example, with Steam open:
`UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_MoveTest -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Noir.Leaderboard.Test 42.5 quit"`

## Required validation

1. Build `GameOff24Editor Win64 Development`; run `Automation RunTests NoirRunner.Leaderboard` (3 tests).
2. Standalone, Steam off: finish a level twice (slower then faster): save keeps the faster; panel shows "Steam offline" and one row.
3. Standalone, Steam on (App 480): finish a level; log `Upload ... ok (rank N)`; Global / Around Player / Friends tabs show rows with your name highlighted. Screenshots of each.

## Open issues

- The level-complete bind only activates once PR #11 (`UNoirProgressSubsystem`) is in the same tree (agreed with the game-systems thread, 2026-12-05). A real level hasn't been played start to finish through the new run flow yet (the Steam test used `Noir.Leaderboard.Test`).
- Player names Steam hasn't cached show `[unknown]` until the next refresh.

## Log
### 2026-12-05: source written, not compiled (Claude)
### 2026-12-05: build PASS, 6/6 automation tests PASS on Taylor's PC, no code changes needed (Claude)
### 2026-12-05: C++ default panel layout + dev test command; Steam test PASS with screenshots (Claude)
