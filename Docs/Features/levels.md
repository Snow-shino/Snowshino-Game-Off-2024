# Levels

## Status and evidence

**2026-12-05: all 10 game levels run on the C++ systems** (`NoirGameMode`, `BP_NoirPlayer`, `BP_NoirEnemy`, `BP_NoirClue`, `BP_NoirFinishLine`, `BP_CardPickup`), switched with `Tools/Setup/noir_migrate_level.py` and checked with `Tools/Tests/noir_level_pie_test.py` (start → every enemy killed with the revolver → clues → finish → Completed, `OnLevelCompleted` with the right level id). Teleporting between spots: a functional check, not a movement or feel test. Screenshots (start, a kill, complete) per level: `<userdir>/Saved/Tests/levels/<level>/`, contact sheets per chapter on the orphan branch `claude/evidence-run-flow` (`levels/`).

| Level | Swapped (enemies / finish / clue / card pickups) | PIE 2026-12-05 | Notes |
|---|---|---|---|
| `L_0-0` | 0 / 1 / 1 / 0 | PASS 10/10 | No enemies: the finish is open from the start |
| `L_0-1` | 6 / 1 / 1 / 2 + 1 tutorial (Revolver) | PASS 10/10 | Has a case (`DA_Case_L_0-1`, 3 of the 6 enemies are suspects; [cases.md](cases.md)), level test re-run 10/10 2026-12-05 |
| `L_0-2` | 4 / 1 / 1 / 7 + slide tip | PASS 10/10 | `BP_TutorialSlide` → `NoirTutorialTrigger` (same spot and text); tip test 6/6: shows, pauses, slide gets under the obstacle a standing run stops at |
| `L_0-3` | 3 / 1 / 1 / 5 | PASS 10/10 | Enemies sit 25 cm into the floor (as the old ones did) |
| `L_1-0` | 5 / 2 / 0 / 6 + 1 tutorial (Switchblade) | PASS 10/10 | Two finish lines, no clue (as before) |
| `L_1-1` | 3 / 1 / 1 / 5 | PASS 10/10 | |
| `L_1-2` … `L_1-5` | 3 / 1 / 1 / 5 each | PASS 10/10 each | Enemy, clue and finish spots identical to `L_0-3`: these look like placeholder copies |
| `L_prototype` | not migrated | — | Old test map, still `GM_Runner` |

After the B&W cel merge (PR 8) the 10 maps were re-migrated and re-tested, PASS 10/10 each (2026-12-05).

Old Blueprint classes (`CBP_Enemy`, `BP_Clues`, `BP_FinishLine`, `PBP_PickupAbility(TUT)`, `BP_TutorialSlide`) are untouched; no level uses them now. No Level Blueprint referenced `CBP_Player` or `GM_Runner`.

Clue data: every old `BP_Clues` used `DA_Clue_0_0`, which has no name, description or art. Each level now has its own `DA_NoirClue_<level>` (so the save tracks clues per level) with placeholder text "Evidence" / "Found at the scene (<level>)." for Taylor to write.

The game opens on `L_MainMenu` (`GameDefaultMap`, 2026-12-05); standalone `-game` check: menu shows, Play opens `L_T-1` with `BP_NoirPlayer` and `NoirGameMode`, PASS 2/2 on 2026-12-31 (`Tools/Tests/noir_standalone_start_test.py`).

Earlier: 11 levels load and run 30 s in 5.8 with no input: smoke test 11/11 PASS 2026-12-03 (`Saved/UpgradeTest/contact_sheet.png`), old player.

## Walking check (2026-12-05)

`Tools/Tests/noir_reach_pie_test.py`: a simple bot walks from the player start to each enemy, clue and the finish (holds forward, jumps at walls, gaps and when stalled), no teleporting unless it gives up. It is not a player: no wall runs, slide jumps or timed platform jumps.

| Level | Reached by walking | Not reached (why) |
|---|---|---|
| `L_0-0` | finish | clue at (-1030, 3170, 1830): fell |
| `L_0-1` | 4 of 6 enemies, finish | first enemy (stalled 15 m from it); clue (stalled 72 m away); enemy 2 (fell) |
| `L_0-2` | none | clue (stalled 593 m away); every enemy and the finish: fell off the platforms |
| `L_0-3`, `L_1-1` … `L_1-5` | none | every target: fell off the first platforms within 2–3 s |
| `L_1-0` | 4 of 5 enemies | enemy 5 (fell); finish (stalled 33 m short) |

What this tells: the levels are gap-jumping routes the bot cannot time, so most "fell" lines mean "needs a real jump", not "unreachable". Two findings stand out and need Taylor's eye:
- **The clue at (-1030, 3170, 1830) is in `L_0-0`, `L_0-1` and `L_0-2`** at the same spot. Each level being a different map, one shared spot is probably a leftover copy: check that it sits on each level's route.
- `L_1-0`: the bot stalled 33 m before the finish; worth a hand check.
Hand play with mouse and keyboard is still Taylor's.
## Contents
| Level | Notes |
|---|---|
| `/Game/Levels/L_MainMenu` | Main menu, default map |
| `/Game/Levels/Ch0/L_0-0` … `L_0-3` | Tutorial chapter |
| `/Game/Levels/Ch1/L_1-0` … `L_1-5` | Chapter 1 |
| `/Game/Levels/Ch2/L_2-0` … `Ch6/L_6-0` | Purgatory greybox chapters, one level each: [greybox-levels.md](greybox-levels.md) |
| `/Game/Levels/L_prototype` | Old prototype map (old systems) |
| `/Game/Levels/Test/L_MoveTest`, `L_RunTest` | Test levels for the new player and run flow (not part of the game) |

## Rules
- Pickups (cards) are placed by hand and don't respawn (Taylor, 2026-12-03). The route through them is the strategy.
- Level Blueprints hold only level-specific triggers.
- A level uses one player (old or new); record here when a level switches to `BP_NoirPlayer`.

## Required validation
Smoke test (load + 30 s, screenshot) for every level after engine or shared-Blueprint changes; full run start → finish with screenshots for any level you change (`Tools/Tests/noir_level_pie_test.py <level>`).

## Log
### 2026-12-05: B&W cel merge re-migrated, slide tip switched, walking check (Claude)
### 2026-12-05: all game levels switched to the C++ systems (Claude)
### 2026-12-04: pillar created (Claude)
