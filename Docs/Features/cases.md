# Cases (solve the murder)

**Decision (Taylor, 2026-12-05):** "solve the case, not just clear the room" — each level has a suspect, the clues you grab mid-run point to which enemy is the real killer, and killing the wrong one makes the case go cold. Speed stays the score. Picked to make Noir Runner feel less like Neon White. Story setting: [STORY.md](../STORY.md).

## Status and evidence

| Piece | State | Evidence |
|---|---|---|
| Source (`UNoirCaseData`, `UNoirCaseComponent`, enemy/game mode/widget hooks) | written 2026-12-05 | branch `claude/project-thread-52jdp1` |
| Compile (GameOff24Editor Win64) | **PASS** 2026-12-05, 0 warnings, first try | worktree `E:\GAMEDEV\NoirRunner_case` |
| Automation `NoirRunner.*` | **PASS** 2026-12-05, 8/8 (incl. `Case.HintClearsMostSuspects`, `Case.ListedCasesAreSolvable`) | |
| `L_CaseTest` + `DA_Case_L_CaseTest` (`Tools/Setup/noir_case_setup.py`) | **PASS** 2026-12-05: 4 suspects bound by actor name | commit 1634b70 |
| PIE `Tools/Tests/noir_case_pie_test.py` | **PASS** 2026-12-05, 18/18: hold fire, clue 1 clears 2, clue 2 exposes, exposed killer shoots, closed (8.64 s, no penalty); wrong kill → cold, killer flees, exit after gunmen, +10 s (13.88 s) | screenshots + contact sheet on orphan branch `claude/evidence-case` (`case/`) |
| `L_0-1` "The Welcome Wagon" (`DA_Case_L_0-1`, map not modified) | **PASS** 2026-12-05: setup bound the 3 enemies nearest the finish (Ma Brass / key, Saint Ignatz / halo, Rattling Pete / chains); automation 8/8; `noir_case_level_pie_test.py` 7/7 (clue exposed the killer, closed, 4.84 s); `noir_level_pie_test.py` 10/10; `L_CaseTest` re-run 18/18 | evidence branch `claude/evidence-case`, `case_levels/L_0-1/` |

## Rules (prototype defaults; Claude picked the ones not marked Taylor, all tunable per case)

1. **Suspects are enemies already placed in the level.** A case lists them by the enemy's actor (object) name, so adding a case never edits the map. Everyone else is a normal gunman.
2. **The killer changes each run (Taylor, 2026-12-05).** It's picked from the suspects at the first key press (`bRandomCulprit`, default on), so you read the clues every run. `FixedCulpritId` with `bRandomCulprit` off is kept for special cases (e.g. a story level).
3. **Suspects hold fire** and wear a tint plus a label over their head: name and traits ("horns / hooves"). Traits are the things clues talk about; Taylor's art can carry them later and the label can go.
4. **Clues give hints.** Picking up a clue reveals one of the killer's traits, the one that clears the most remaining suspects (ties random), and shows its hint text ("Scorched hoofprints through the spilled gin. The killer walks on hooves."). Suspects without that trait go grey and read "(cleared)". Clues found in earlier runs still work (they just look faded).
5. **Exposed.** When only one suspect is left, they're labelled THE KILLER and (`bCulpritFightsWhenExposed`, default on) draw and shoot like a gunman.
6. **Case closed:** kill the killer, at any time (a lucky guess before the clues counts too). The killer counts as one enemy in the room clear: the exit opens when the gunmen and the killer are down.
7. **Cold case:** kill an innocent suspect while the case is open. The killer slips away (vanishes), the exit opens once the gunmen are down, and the run pays `ColdCasePolicy`: **TimePenalty** (default, +10 s added to the final time, still on the leaderboard) or **FailRun** (reload like a death). Killing suspects after the case is closed or cold costs nothing more.
8. **Results.** `FNoirLevelResult` gains `CaseOutcome` (None / Open / Closed / Cold), `CulpritName`, `PenaltySeconds` (already inside `TimeSeconds` / `TimeMilliseconds`, so the leaderboard needs no change). Existing fields are unchanged.

Levels without a case play exactly as before.

## Owner and contract

- **Data:** `UNoirCaseData` (`DA_Case_<level>` in `/Game/BPS/Cases/`): `LevelId`, `CaseTitle`, `Brief`, `ClosedLine` (the lead on your own murder), `ColdLine`, `Traits` (id, label, hint text), `Suspects` (id, `EnemyActorName`, name, tint, traits), rules (`bRandomCulprit`, `FixedCulpritId`, `ColdCasePolicy`, `ColdCasePenaltySeconds`, `bCulpritFightsWhenExposed`). Listed in *Project Settings > Game > Noir Runner > Cases* (`+Cases=` in `Config/DefaultGame.ini`).
- **Runtime owner:** `UNoirCaseComponent` on `ANoirGameMode` (`GameMode.Case`). Loads the level's case in `InitGame`, binds suspects as enemies begin play (`ANoirGameMode::TryBindSuspect`, called from `ANoirEnemy::BeginPlay`), picks the killer in `StartRun`, turns clue pickups into hints (`RevealHint`, from `CollectClue`), decides Closed/Cold (`NotifySuspectKilled`, from `NotifyEnemyKilled`). `OnCaseChanged` for UI.
- **Enemy:** `ANoirEnemy` shows the suspect state it is given (`ENoirSuspectState`: Suspect, Cleared, Exposed, Fled), holds fire unless Exposed; `SuspectLabel` text component; `OnSuspectStateChanged` Blueprint hook for art/sound.
- **UI (presentation only):** HUD `CaseText` top-left ("Suspects 4. Find clues." → "Suspects 2. Killer: horns" → "THE KILLER: Lefty Sauer" → "CASE CLOSED: Lefty Sauer" / "CASE COLD"); start screen `CaseText` (title, brief, "Kill the killer. Only the killer."); complete screen title CASE CLOSED / COLD CASE and `CaseText` (who did it, penalty, closed/cold line).
- **Debug:** console `noir.Case.Culprit <suspect id>` or `Case.SetForcedCulprit` forces the killer.

## Authoring a case

1. Pick 3–4 placed enemies as suspects, ideally in one readable group the route passes.
2. Give each 2 traits so that every suspect differs from every other by at least one trait (`NoirRunner.Case.ListedCasesAreSolvable` checks this). With N suspects and C clues: 1 clue can clear many if traits are unique; with paired traits (like the test case) it takes 2.
3. Write hint texts that end by naming the trait plainly.
4. Add it in `Tools/Setup/noir_case_setup.py` (it reads actor names), run it, add the `+Cases=` line.

## Files and assets

- `Source/GameOff24/Public/NoirCaseData.h`, `NoirCaseComponent.h`, `Private/NoirCaseComponent.cpp`, `Private/Tests/NoirCaseTests.cpp`; hooks in `NoirEnemy`, `NoirGameMode`, `NoirWidgets`, `NoirRunTypes.h`, `NoirGameSettings.h`.
- `/Game/Levels/Test/L_CaseTest` (copy of `L_RunTest`: 2 gunmen at x −1500, 4 suspects in a row at x −900, 2 clues at x −2800, finish at x −200).
- `/Game/BPS/Cases/DA_Case_L_CaseTest`, `/Game/BPS/Clues/DA_NoirClue_CaseTest_A`, `_B`.
- `Tools/Setup/noir_case_setup.py`, `Tools/Tests/noir_case_pie_test.py`.

## Required validation

Automation `NoirRunner.Case.*`; PIE `noir_case_pie_test.py` (closed run: hold fire, clue 1 clears 2, clue 2 exposes, exposed killer shoots, closed, result; cold run: wrong kill → cold, killer gone, exit after gunmen, +10 s). Screenshots: start brief, suspects, after each clue, exposed, closed, cold, both complete screens.

## Placeholder cases (Claude, 2026-12-05; Taylor to rewrite)

Every case's closed line gives the detective one more piece of their own murder (see [STORY.md](../STORY.md)).

| Level | Case | Victim | Suspects (traits) | Lead on your murder |
|---|---|---|---|---|
| `L_CaseTest` | The Bathtub Gin Job | Old Moss, bootlegger, drowned twice | Lefty Sauer (horns, hooves), Dolores Vane (horns, wings), The Deacon (tail, hooves), Mickey Two-Times (tail, wings) | A matchbook from THE EMBER ROOM, same as the one in your coat |
| `L_0-1` | The Welcome Wagon | A doorman of the Waiting Room, found with his own key down his throat | 3 suspects, one unique trait each (tutorial: one clue, one killer) | The doorman's ledger lists you as arriving "early" |
| `L_0-2` | Last Call | A torch singer whose voice was cut out | | She sang the night you died, at the Ember Room |
| `L_0-3` | Ash on the Lapels | A cigar roller, burnt with his own stock | | Your brand of cigar; someone bought a box in your name |
| `L_1-x` | (chapter 1: the Ember Room crowd) | | | Each points closer to who pulled the trigger on you |

## Open issues

- `L_0-1`: its only clue sits on a platform ~45 m above the suspects' floor (z 1830 vs −2670); from there the suspects are tiny with no readable labels. Whether the normal route passes it is unchecked (tests teleport): hand-play it. One clue + 3 single-trait suspects names the killer at once (tutorial by design).
- Start screen: the level title shows the map name, and a suspect label in view can show through the title text.

- First screenshots (2026-12-05): suspect bodies are black, so the tint only shows on the eye dot; labels were tiny (enlarged in 3e62dfc: re-run 18/18 PASS, readable from the overview spot; walls can still clip them); the test map's start title is the map name (it's not in the level list).

- Traits are shown as text labels; real art (horns, wings) would read better and free the label.
- Suspects all use the gunman sprite, told apart by tint and label.
- A level's clue count limits how much deduction there is: real levels have 0–1 clues today.

## Log
### 2026-12-05: Taylor chose "change the killer each run"
### 2026-12-05: prototype source, test map setup and PIE test written (Claude)
## Flow pass, 2027-01-01

Taylor requested uninterrupted routes. Astra's change lets runners pass through cleared suspects. Their visibility collision remains active for shots and the existing wrong-kill penalty. Verify the case test and the Roll Call approach with both clues.

PASS L_CaseTest PIE 18/18, including the cold-case penalty. The Roll Call traversal script uses direct damage within 11 m to isolate movement from aim. It checks both clues, the closed outcome and the finish gate.
