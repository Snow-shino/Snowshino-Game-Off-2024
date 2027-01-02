---
name: speedrun-level-design
description: Design and test first-person speedrun levels for movement shooters and melee runners. Use for route blockouts, shortcut design, encounter placement, pickup timing, visual navigation and split analysis, especially Noir Runner.
---

# Speedrun level design

Build an original course from the game's movement and objectives. Judge the first clear and the fastest repeat separately.

## Study and translate

- [Ben Esposito on Neon White](https://www.gamedeveloper.com/business/-neon-white-and-designing-for-player-creativity) describes prototyping encounters separately, then finding shortcuts in the joins. A familiar sequence becomes a new puzzle when the player saves an earlier card. Give a pickup an obvious immediate use and a second, later use. Leave room for improvisation.
- [Smackdown's iterations](https://gameinformer.com/feature/2022/11/16/how-a-neon-white-level-is-made) show how an apparently useless pickup and ambiguous enemy spacing undermine confidence. Remove decoys. Make the action legible before commitment. Stagger precision platforming, aiming and inventory decisions.
- [Blargis on Bloodthief](https://www.tactical-reload.com/interviews/bloodthief-interview) distinguishes rewarding discoveries from accidental, immersion-breaking skips. [Speedrunner feedback](https://www.youtube.com/watch?v=4WMusTf6m40) informs iteration. Test unintended lines before sealing them. Preserve skilled discoveries that respect the objective and leave other routes meaningful.
- [Bloodthief play observations](https://www.bigbossbattle.com/bloodthief-review/) describe the initial difficulty of reading a course at speed. Use the approach to introduce the next move, then vary its context. Place the next target where the previous action sends the camera and velocity.

## Build a course

1. Read actual movement, camera, collision, attack, pickup and exit rules. Record units, walk and boosted speed, jump arc, wall contact reach, slide clearance, dash duration, recovery and lethal surfaces. Check overrides in the running game. Separate engine limits from safe design margins.
2. Draw a directed graph from spawn to finish. For each beat write the visible landmark, entry speed, action, exit heading, target and resources left. Mark mandatory kills, decision clues and gates. Trace a legal route for every randomized outcome. An enemy behind the player risks a forced reversal.
3. Block each beat separately. Establish one legible running line with a visible landing, enough approach and a place to recover. Reserve contrast and negative space for the route. Check from eye height at the last safe input point, including while sliding.
4. Join beats with momentum. Give a straight enough to accelerate, a change of direction or elevation, then a payoff. Place enemies on the outgoing sightline. Let players shoot during a landing or cross a pickup while aiming. Give a difficult jump its own attention window.
5. Add a shortcut with a specific cost. Spend a stored jump to cut a corner or line up a dash through a target. Rejoin before the next mandatory action. Give the base line a benefit such as evidence, ammunition or a forgiving landing. Test what happens when the resource is spent early.
6. Estimate traversal edge to edge. For simple ballistic motion use time = (upward speed + sqrt(upward speed² - 2 × gravity × rise)) / gravity. Multiply by horizontal speed, then reserve margin for takeoff and landing. Check wall contact distance, exit velocity and turning space. Validate with live physics.
7. Build using the project's layout owner. Keep collision, visible geometry and pickups aligned. Run both routes from spawn. Check for hidden blockers, fatal misses, one-way traps, skipped objectives and cheap routes. Rebuild only the requested map.

## Iterate from evidence

- First clear. Watch an unfamiliar player without coaching. Record the first hesitation, missed landing, wrong turn and forced stop. If footage needs narration to explain the next action, change the sightline or placement.
- Repeat runs. Time the same entry and rejoin points for both lines. Record speed, card state, kills, clues and recovery time. Compare successes and misses. If setup eats the time saved, improve the exit or shorten the shortcut.
- Change one variable per pass. Recheck the affected beat and its neighbors. Tune ranks from played runs. Report static checks, scripted traversal, actual play and feel separately. Flight and teleport tests prove placement only.

## Noir Runner

Read AGENTS.md and Docs/Features/greybox-levels.md, player-movement.md, weapon-cards.md and cases.md. Use Tools/Setup/greybox/greybox_levels.py and greybox_layout.py. Keep the normal route card-free. Use current LIMITS and verify against the player Blueprint. Give both clues a clear path before suspects, preserve the wrong-kill penalty and make the exit readable after the last kill. Protect hand art. Rebuild via noir_greybox_build.py for the selected ID, run noir_greybox_pie_test.py and a movement pass. Use -nosound and a separate userdir. Deliver gameplay views through the project Drive folder.
