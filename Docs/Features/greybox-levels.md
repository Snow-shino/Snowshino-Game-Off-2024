# Greybox levels: the purgatory chapters


## First Night, Last Ferry waterfront • 2027-01-01

Taylor approved the darker waterfront direction and asked for handcrafted levels with a clear first run and a rewarding faster line. This pass targets /Game/Levels/ChT/L_T-1 only. [In-game view](https://drive.google.com/file/d/1rEYYYQb1g1pQbJFzhblyFyhVpOqPcoRR/view).

- greybox_tutorial.t1_first_night owns collision. Keep the movement-only opening, 3 m and 4 m jumps and 1.15 m shutter clearance. Slide along the left edge and jump at about 15 m to skip the middle pier. The extra lip begins at 26.5 m for shorter jumps. The measured fast run was still airborne above it. This test demonstrates the skip, not a required landing on the lip.
- The original blunt wall at 53 m caught the player coming out of the slide. A 13 m taper now guides the left side of the corridor into a continuous red wall at 50 m. No movement tuning changed.
- first_night_art.dress places nonblocking waterfront scenery, the elevated railway, customs clock, moon and wharf. The builder reads the existing precinct palette, uses cylinders for circular silhouettes and keeps the traversal colors. Rebuild only L_T-1 with noir_greybox_build.py. All generated actors use NoirGreybox.
- Run Tools/Tests/noir_ferry_test.py with normal and fast separately on L_T-1 using -game -nosound -benchmark -fps=60 -windowed -ResX=1280 -ResY=720 and isolated userdirs. The script sends gamepad events from spawn, holds forward and samples horizontal speed per tick. Logs are in Saved/Tests/Ferry under each userdir.

| Scripted route | Initial time | Revised time | Minimum speed between slide exit and first wall split, before → after |
| --- | ---: | ---: | ---: |
| Two jumps | 10.300 s | 7.667 s | 2.03 → 16.34 m/s |
| Slide jump | 9.367 s | 6.783 s | 2.11 → 16.01 m/s |

One run per route per layout. The revised shortcut saved 0.884 s at the finish. These are regression samples, not rank targets. [Baseline screenshots](https://drive.google.com/file/d/1knLwu-EHfG3YOjVTGkHAfI18sHoXhJI9/view) and [revised screenshots](https://drive.google.com/file/d/1uEIaxnpTZlUd1Gx45xmuvmdn8WILcudj/view).

Win64 editor build PASS. Both standalone routes PASS. Greybox PIE PASS 10/10 for placement and completion using its flying camera. Manual controller play, comfort and packaged build of this revision NOT RUN. Watch the visibility of landing edges against the water and the last tutorial tip persisting briefly on results.

## Roll Call route revision, 2026-12-31

Taylor requested a speedrunning layout study. Astra's proposed route for /Game/Levels/Ch2/L_2-0 uses the existing precinct art and the project skill .agents/skills/speedrun-level-design. The generator in Tools/Setup/greybox/greybox_levels.py owns gameplay. precinct_art.py dresses it.

Run through the lobby, jump to the desk and take the cabinet wall or the floating drawers. Collect the first clue on arrival. Round the flood on the right or spend the revolver to reach the upper gallery. Both lines pass the roster before the suspects. Slide through the broken corridor, turn left into the evidence vault and keep the blade for the flood crossing or take the desks. Clear the interrogation room to open the elevator. Check the base line and the two cuts separately. The case, enemy counts and normal card-free traversal remain the design constraints.
**Ask (Taylor, 2026-12-05):** start the five map ideas (The Precinct Below, Neon Graveyard, The Infinite Hotel, Speakeasy Inferno, The Morgue Express) as levels "and then I'll replace like that". Neon White and Bloodthief style level flow. "We can use a lot of planes ... I'll draw buildings. So like super low poly, like flat walls, and then I'll just put like planes of whatever in there."

## What a greybox level is here

- **Boxes and flat cards only.** Every solid is the engine cube, scaled (`/Engine/BasicShapes/Cube`). Kinds: `floor`, `wall`, `wallrun` (walls meant for running, drawn red), `cover`, `ledge`, `beam` (slide under it, yellow), plus `art` cards: 1 cm planes with no collision where Taylor's drawings go (signs, doors, facades, the case board). `water` / `fire` are no-collision surfaces over a pit: you fall through and die at the level's kill height.
- **Taylor's art on top:** put your own planes anywhere. A rebuild only deletes actors tagged `NoirGreybox`, so anything you add by hand stays. To replace a greybox art card, hide or delete it and put yours in its place (if you delete one, it comes back on the next rebuild; change the layout instead, or just stop rebuilding that level).
- **Look:** `/Game/Levels/Greybox/M_Greybox` (colour parameter + 1 m / 4 m world grid lines) and `MI_GB_<Kind>`. Sky, lights, fog and the B&W cel post process volume are copied from `L_0-1` when a map is first made. Wall-run walls and fire use CustomDepth stencil 2 / 1 so they keep their colour through `M_BNW_Cel`.
- **Flow rules (Claude, from Taylor's "Neon White / Bloodthief" ask):** one fast main line; jump gaps ≤ 5.5 m, wall runs ≤ 15 m, slides under 1.15 m beams (limits in `greybox_layout.LIMITS`, from the new player's movement numbers). **The base route never needs a card**; card abilities (revolver double jump, switchblade dash, ...) make shortcuts or safer lines, so the route through the pickups is the strategy and a card retune can't softlock a level.
- **Each level has a case** ([cases.md](cases.md)): 3 suspects (3 enemies with a label), 2 clues (one on the main line, one on a short detour), placeholder story text that adds a lead on the detective's own murder.

## Levels

Play order in Case Files (Claude, 2026-12-05): **Intake** (tutorial, new) → the jam's Chapter 0 and 1 as they were → the purgatory chapters 2–6, getting harder. The Morgue Express and The Infinite Hotel swapped places (2026-12-05) so the 14-enemy hotel loop is the finale. Rank times on the `+Levels` lines are placeholders from the route length (`Level.rank_targets()`: route at 10 m/s + 0.6 s per enemy + 1.5 s per clue); Taylor tunes them after playing. `Tools/Setup/greybox/greybox_config.py` rewrites those lines.

**Intake** (Taylor, 2026-12-05: "give a tutorial on the first one, so like no weapon pickups on the first level, and then just getting used to movement, kind of like how Neon White does it ... little tutorials on each one, gradually increasing difficulty"). One new thing per level, a tip (`ANoirTutorialTrigger`) right before it, then you use it straight away:

| Level | Teaches | Enemies |
|---|---|---|
| `/Game/Levels/ChT/L_T-1` "First Night" | run, jump, slide under beams, wall run, wall to wall. **No cards, no enemies** (the exit is open from the start) | none |
| `L_T-2` "Six Bullets" | revolver: shoot; right click = double jump up a 3.2 m ledge | gunmen |
| `L_T-3` "Cut Corners" | switchblade: stab; dash across an 11 m gap; a dash through three in a row | gunmen |
| `L_T-4` "Knuckle Down" | brass knuckles: punch lunge; ground slam from a balcony into a crowd | gunmen + first strafer |
| `L_T-5` "Typewriter" | tommy gun: hold fire; air recoil | gunmen + tommy-gun goons |
| `L_T-6` "Open and Shut" | the first case: one clue, one killer | 3 suspects + a strafer |

Tutorial levels are the only ones where a card ability is required (the card sits right before the spot; R restarts if it was wasted).

**Purgatory chapters** (one level each):

| Level | Chapter | Case | Route | Enemy types |
|---|---|---|---|---|
| `/Game/Levels/Ch2/L_2-0` "Roll Call" | The Precinct Below | Desk sergeant, pen through the eye | lobby → front desk → filing-cabinet wall run over the flood → bullpen (case board, records gallery or side walk, roster, suspects and switchblade) → slide under the collapsed ceiling → left turn into the evidence vault → floating desks (or a dash) → interrogation room | gunmen, strafers |
| `/Game/Levels/Ch3/L_3-0` "Plot Twist" | Neon Graveyard | Priest buried face down | crypt roof → tombstone roof → alley wall run between mausoleum towers → chapel roof (altar clue, bell tower clue B) → slide under the fallen arch → slabs → crypt row → gate wall run (or dash) | + a sniper, a tommy-gun goon |
| `/Game/Levels/Ch4/L_4-0` "Last Stop" | The Morgue Express | Brakeman nailed into a coffin | five train cars: luggage, drawers (slide under a gurney), dining (suspects), flatcar (crate clue), engine | strafers, tommy-gun goons |
| `/Game/Levels/Ch5/L_5-0` "Last Call" | Speakeasy Inferno | Torch singer's voice cut out | balcony → chandeliers over the fire pit → bar + VIP booth → stage → crate stairs → catwalk wall run → office | all four |
| `/Game/Levels/Ch6/L_6-0` "Room 1313" | The Infinite Hotel | Night manager out the window | the same square hallway three times, one floor down through a hole each lap; the painting that changed is the clue; lap 3's floor is broken (wall runs) | all four, 14 enemies |

Enemy types: [enemies.md](enemies.md) (2026-12-05 log).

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

## Precinct art pass (Taylor, 2026-12-31)

Reference: [modular precinct mockup](https://drive.google.com/file/d/1-ttAgkYAGPneOH87g-dw6PIlQ51UwD3O/view). L_2-0 uses the existing layout as the gameplay owner. The precinct builder adds a stepped tower, black canopy, colonnade, flooded streets and ink details with flat materials in /Game/Levels/Ch2. Keep the wall-run lane and pickups clear, retain the two drawer landings, and avoid new collision or changes to the other levels. Rebuild only tagged scenery. Verify in fresh PIE from the spawn, wall run, vault and finish, including screenshots and case completion.
UE 5.8 editor build PASS. Rebuild and fresh PIE PASS 12/12. [13 in-game views](https://drive.google.com/file/d/1GrLTl94QOblpXWGhmxXzCMmStp3V6R-S/view). The existing case and route remain playable in the scripted test. The test uses flight and direct damage, so hand-play and wall-run feel are NOT RUN. The flood reads dark and the vault and exit still have broad white surfaces.

## Flow pass, 2027-01-01

Taylor requested faster, smoother routes. Astra's layout changes target First Night and Roll Call only. Use the existing greybox builders, preserve hand art and verify the card-free line, the gallery and the blade cut. Test from spawn with movement input and capture the approach, turns and exit. Keep case resolution and scoring with the game mode.

First Night extends the wall approach from 4 to 8 m and the recovery platform from 6 to 12 m. The first wall is 1.1 m off center. The second pair overlaps by 2 m. The original landing left a fast player airborne at the second takeoff. The longer platform gives the player time to land and jump again.

Roll Call places both clues on the descent from the cabinet wall, before the route splits. The second clue leads the first suspect by 11.7 m, about 1.3 s at running speed. The suspects are staggered 2 m apart along the route. The slide now opens into a diagonal turn with a sightline into the vault. The side walkway and floating desks form the base route. The upper cut uses the revolver and the blade dash.

**Verification** UE 5.8 editor build, static checks and both map rebuilds PASS. The standalone tests use simulated controller input from spawn, a fixed 60 fps, invulnerability and proximity damage. They check the real exit and case result. Times are traversal measurements, not rank targets. [29 gameplay screenshots](https://drive.google.com/file/d/1wpbWyQ4RUPXCNj5dSsHi3KOSP1SfbKcm/view?usp=drivesdk).

| Route | Reached second clue | Vault | Finish | Result |
|---|---:|---:|---:|---|
| First Night | — | — | 8.22 s | PASS, slide, wall runs and exit |
| Roll Call, walkway and desks | 5.47 s | 10.22 s | 13.78 s | PASS, both clues and closed case |
| Roll Call, revolver and blade | 5.47 s | 9.98 s | 12.20 s | PASS, both clues and closed case |

The shortcut saved 1.58 s. The test sampled 34 m/s during the dash. The scripted turn still drops to 9 m/s in the vault. Physical controller feel, unaided combat, alternate frame rates and other levels NOT RUN. The saved test uses direct damage to isolate movement. The editor's experimental toolset startup reported missing PythonTestRunner in standalone. The game scripts completed independently.

Reproduce with `Tools/Tests/noir_flow_test.py` on /Game/Levels/ChT/L_T-1 and /Game/Levels/Ch2/L_2-0. Run each with -game -nosound -benchmark -fps=60, a separate -userdir and -ExecCmds="py <absolute script path>". Append fast inside the command for the shortcut. See Saved/Tests/Flow/results.txt under each userdir. Evidence directories under Saved/AstraQA are Intake5, Base4, Fast2, FlowCase and FlowAuto.
## Roll Call vault pass

Final route checks PASS. Both scripted runs collected two clues, picked up the spare revolver, shot the exposed killer and reached the exit. The walkway took 13.82 s and the gallery with blade dash took 12.03 s. The script uses in-game movement and a real revolver shot against the killer, with invulnerability and direct damage for other enemies. Vault entry still slows to 9 m/s. Hand play NOT RUN. [24 in-game views](https://drive.google.com/file/d/1FnNuSk3rBbZAFszqZP0pphFIKR0RSuyF/view?usp=drivesdk).

Taylor wants a flowing slide into a shot. Open the inside of the corner, extend the landing into the vault and frame the first gunman with the arch. Rejoin both routes on a revolver before the suspects. Check the case, card use, corner speed and exit from spawn on each route.

The first build passed the walkway route in 13.80 seconds with both clues and a revolver kill at 6.95 seconds. The vault still dropped from 16.15 to 9 m/s. The gallery overshot the spare revolver, so the second build moves it 2.3 m farther down the route and staggers the suspects beyond it. Static checks and rebuild PASS. [First build captures](https://drive.google.com/file/d/1biU7fs3b20vkA2XbRqjAobfWQ_bWVoU8/view?usp=drivesdk). [Intake concept art](https://drive.google.com/file/d/1MILvmV1ed1K2MBP2FsIjMSCWIFe5TrdW/view?usp=drivesdk). [Landmark concept art](https://drive.google.com/file/d/1AuLibQYVc6IlNLjZ687j1n0SMC3Qnpfx/view?usp=drivesdk).
