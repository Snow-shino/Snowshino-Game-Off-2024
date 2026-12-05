# Level ranks: target times per level (S / A / B / C / D)

Taylor (2026-12-05): "per level it's like a certain expectation of seconds and a rank expectation of how fast you got it done." Rewrite of the old ranking in C++.

## What the old system was (found 2026-12-05, from asset strings; graphs not opened)
- `Content/BPS/Goal/St_Leaderboard` (struct: `LevelName`, `PlayerName`, `PlayerSteamID`, `Rank`, `BestTime` default 9999) and `DT_LevelName` (rows `L_0-0` … `L_0-5` only).
- `GM_Runner` → `SetLeaderboardData` ("send timer results for leaderboard"): reads `DT_LevelName`, compares times (`LessEqual`) to set `BestTime` / `Rank`.
- `WBP_LevelComplete`: "Time: {time}", "Best Time: {bestTime}" and a `Rank` binding.
- No per-level target times or letter grades were found: "Rank" there was the leaderboard position, not a grade. Replaced by `UNoirLeaderboardSubsystem` (best times, Steam position) and this rank system (grades).

## Owner and contract
- **Data:** each level in Project Settings > Game > Noir Runner > Levels has `RankTargets` (S, A, B, C seconds). Set only S and the rest follow: A = S × 1.25, B = S × 1.5, C = S × 2. Slower than C is D. Levels without targets use `DefaultRankTargets` (placeholder S = 60 s in `Config/DefaultGame.ini` until Taylor tunes each level).
- **Logic:** `UNoirRankLibrary` (`Source/GameOff24/Public/NoirRankTypes.h`), pure, no state. Compared in whole milliseconds like the leaderboard; at or under the target earns the rank.
- **Time used:** `FNoirLevelResult.TimeSeconds`, which already includes the cold-case penalty (PR #12), so a cold case can cost a rank (agreed with the case thread, 2026-12-05).
- **Best rank** = rank of the best time (`GetBestRank`); nothing extra is saved.
- **Shown:** level-complete screen `RankText` under the time ("RANK A | S at 0:40.000 (2.50 s faster)", colour per rank); leaderboard panel rows get the rank letter.

## Tuning a level
Add `RankTargets=(S=38.5)` (or all four) to its `+Levels=(...)` line in `Config/DefaultGame.ini`, or edit in Project Settings.

## Status and evidence
| State | Result |
|---|---|
| Source written | 2026-12-05, branch `claude/project-thread-t5gakw` (stacked on #11) |
| Compiled | PASS 2026-12-05 on Snows-Hub (7da99cb) |
| Tests `NoirRunner.Rank.*` | PASS (11/11 `NoirRunner.*`) |
| Complete screen screenshot (`Noir.Rank.TestComplete 55 70 85 110 130`, Standalone L_MoveTest) | PASS: S, A, B, C, D as expected. [S](images/level-ranks/rank_S.jpg), [B](images/level-ranks/rank_B.jpg), [D](images/level-ranks/rank_D.jpg), [leaderboard row with rank](images/level-ranks/leaderboard_with_rank.jpg) |

## Open issues
- The default complete-screen column widens when the rank line includes the next-rank hint (~520 px vs ~320 px); fine for now, a styled WBP can fix the width.
- Placeholder targets: every level is S at 60 s until tuned from real runs.
- Level select doesn't show best rank yet (`UNoirRankLibrary::GetBestRank` is ready for it).
