# Greybox levels: the purgatory chapters

**Ask (Taylor, 2026-12-05):** start the five map ideas (The Precinct Below, Neon Graveyard, The Infinite Hotel, Speakeasy Inferno, The Morgue Express) as levels "and then I'll replace like that". Neon White and Bloodthief style level flow. "We can use a lot of planes ... I'll draw buildings. So like super low poly, like flat walls, and then I'll just put like planes of whatever in there."

## What a greybox level is here

- **Boxes and flat cards only.** Every solid is the engine cube, scaled (`/Engine/BasicShapes/Cube`). Kinds: `floor`, `wall`, `wallrun` (walls meant for running, drawn red), `cover`, `ledge`, `beam` (slide under it, yellow), plus `art` cards: 1 cm planes with no collision where Taylor's drawings go (signs, doors, facades, the case board). `water` / `fire` are no-collision surfaces over a pit: you fall through and die at the level's kill height.
- **Taylor's art on top:** put your own planes anywhere. A rebuild only deletes actors tagged `NoirGreybox`, so anything you add by hand stays. To replace a greybox art card, hide or delete it and put yours in its place (if you delete one, it comes back on the next rebuild; change the layout instead, or just stop rebuilding that level).
- **Look:** `/Game/Levels/Greybox/M_Greybox` (colour parameter + 1 m / 4 m world grid lines) and `MI_GB_<Kind>`. Sky, lights, fog and the B&W cel post process volume are copied from `L_0-1` when a map is first made. Wall-run walls and fire use CustomDepth stencil 2 / 1 so they keep their colour through `M_BNW_Cel`.
- **Flow rules (Claude, from Taylor's "Neon White / Bloodthief" ask):** one fast main line; jump gaps ≤ 5.5 m, wall runs ≤ 15 m, slides under 1.15 m beams (limits in `greybox_layout.LIMITS`, from the new player's movement numbers). **The base route never needs a card**; card abilities (revolver double jump, switchblade dash, ...) make shortcuts or safer lines, so the route through the pickups is the strategy and a card retune can't softlock a level.
- **Each level has a case** ([cases.md](cases.md)): 3 suspects (3 enemies with a label), 2 clues (one on the main line, one on a short detour), placeholder story text that adds a lead on the detective's own murder.

## Levels

| Level | Chapter (Case Files) | Case | Route |
|---|---|---|---|
| `/Game/Levels/Ch2/L_2-0` "Roll Call" | The Precinct Below | Desk sergeant, pen through the eye | lobby → jump → front desk → filing-cabinet wall run over the flood → bullpen (case board clue, suspects, mezzanine with clue B + switchblade) → slide under the collapsed ceiling → drop into the evidence vault → floating desks (or a dash) → interrogation room, elevator exit |
| `/Game/Levels/Ch3/L_3-0` "Plot Twist" | Neon Graveyard | Priest buried face down | crypt roof → drop onto the tombstone roof → right turn, alley wall run between two mausoleum towers → chapel roof (altar clue, suspects, bell tower with clue B + switchblade) → slide under the fallen arch → descending slabs → crypt row → gate wall run (or dash) → cemetery gate |
| `L_4-0` "Room 1313" | The Infinite Hotel | (layout written, not built yet) | the same square hallway three times, each lap one floor down through a hole; the painting that changed between laps is the clue; lap 3's floor is broken (wall runs) |
| `L_5-0` "Last Call" | Speakeasy Inferno | (layout written, not built yet) | balcony → chandeliers over the fire pit → bar + VIP booth → stage → crate stairs → catwalk with a wall run → office |
| `L_6-0` "Last Stop" | The Morgue Express | (layout written, not built yet) | five train cars: luggage, drawers (slide under a gurney), dining (suspects), flatcar (crate clue), engine |

All are listed in *Project Settings > Noir Runner > Levels* with their chapter name, so the Case Files menu (PR 13) shows one column per map.

## Files

- `Tools/Setup/greybox/greybox_layout.py`: the layout language (a cursor that walks forward; boxes, enemies, cards, clues, camera spots in its frame; route checks). Plain Python.
- `Tools/Setup/greybox/greybox_levels.py`: the five levels and their cases. **Edit a level here**, then rebuild it.
- `Tools/Setup/greybox/greybox_preview.py [out] [L_x-0 ...]`: checks every level (gap limits, overlapping solids, actors inside walls or floating) and draws a plan + side view PNG. Needs `matplotlib`. Runs anywhere.
- `Tools/Setup/greybox/noir_greybox_build.py [L_x-0 ...]`: builds the maps in an editor (`-ExecCmds="py ..."`), writes `DA_Case_<level>` and `DA_NoirClue_<level>_<A|B>`, saves, quits. Log: `<saved>/ClaudeScripts/greybox_build.txt`.
- `Tools/Tests/noir_greybox_pie_test.py L_x-0`: PIE pass with a screenshot from every camera spot in the layout, then clues → killer → clear → finish. Results and pictures: `<saved>/Tests/greybox/<level>/`.

## Status and evidence

| Piece | State | Evidence |
|---|---|---|
| Layouts L_2-0 … L_6-0 | written 2026-12-05; `greybox_preview.py` 0 problems | plan PNGs in project files `gameplay-tests/greybox/` |
| Build L_2-0, L_3-0 | NOT RUN yet | |
| PIE | NOT RUN yet | |

## Open issues / next

- Nobody has played these with mouse and keyboard; gap lengths are from the movement numbers, not from feel. Expect to tune.
- Taylor's set pieces that need a small Blueprint each (not in the greybox): the speakeasy stage collapsing mid-run, the train world scrolling past, the hotel hallway changing while you look away.
- Suspects all use the gunman sprite (see cases.md).
