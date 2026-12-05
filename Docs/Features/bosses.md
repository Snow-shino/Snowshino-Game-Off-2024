# Bosses

## Status and evidence
Source present 2026-12-05 on branch `claude/project-thread-xgj0im` (stacked on the game systems branch, PR #11). Compile, automation, editor setup and PIE: see the table below (NOT RUN until filled in).

| Gate | Result | Evidence |
|---|---|---|
| Compile `GameOff24Editor` | PASS 2026-12-05 | `Build.bat ... -NoHotReloadFromIDE`, Result: Succeeded (before and after the fixes below, and for the bullet-hell commit 4fa6a35) |
| Automation `NoirRunner.Boss.PhaseIndexForHits` | PASS 2026-12-05 | `Automation RunTests NoirRunner`: 7/7 Success, exit 0 |
| Editor setup `Tools/Setup/noir_boss_setup.py` | PASS 2026-12-05 | `<saved>/ClaudeScripts/boss_setup_out.txt`: DONE, L_BossTest 34 actors. First run crashed the editor (post-process struct kept across the level switch); now copied as text |
| PIE `Tools/Tests/noir_boss_pie_test.py` in `L_BossTest` | PASS 2026-12-05, 16/16 | `<saved>/Tests/boss/boss_results.json`; screenshots 01-10 + contact sheet on branch `claude/evidence-boss`. Run 1 was 13/16: volley bullets (fan, ring) blocked each other and popped at spawn, the first relocate could pick the spot the boss already stood on, the test waited in wall time. All three fixed. Re-run 16/16 after the look fixes below (pictures in `boss-2026-12-05-v2`). **Bullet hell (4fa6a35): 17/17**, phase 2 up to 49 boss bullets at once, phase 3 20+; pictures in `boss-2026-12-05-v3`. Frame time with 20+ boss bullets: 20-49 ms average across runs, worst 69-103 ms, measured in PIE with 3 other editors running, so not a real budget number |
| Blueprint compile `-run=CompileAllBlueprints` | PASS 2026-12-05 | 0 errors, 0 warnings, 0 failed to load (the 2 commandlet errors are the known GameFeatureData asset-manager ones) |
| Feel (mouse and keyboard) | NOT RUN | |

## Design (Taylor, 2026-12-05)
"Work on the boss system. Make their health bar appear in their lower bit. Make it kind of work like Neon White, but I'm gonna make it a bit better." Bosses are suspects in the player's own murder (lore: `Docs/STORY.md` on the case branch, PR #12). Boss ideas from the project chat: The Partner (mirrors you, steals your cards), The Mob Boss (name the right goon to make him vulnerable; ties into the solve-the-case system, PR #12), The Widow (lying clues), The Coroner (stitches the dead back up), the little demon (final twist).

How a fight works (Claude's defaults, tunable in data):
- The boss sleeps until you walk into its **arena** (`ANoirBossArena` trigger). Walking in also starts the run timer, like touching the finish does.
- The **health bar sits at the bottom of the screen**: title, name, **one segment per hit**, the phase line, and a "SHIELDED" line. A lost segment flashes white.
- **Any damaging hit counts as one** (`HitsToKill`, default 9) whatever the card, with a short after-hit window (`HitInvulnerability` 0.5 s) so a Tommy Gun burst can't delete it. The ground slam's radial damage counts too.
- **Neon White-like chase:** after each hit it jumps to another of the arena's boss points (`bRelocateOnHit`), so you route to it.
- **Phases** start at a health fraction (1, 0.66, 0.33). Between phases it is untouchable for `PhaseTransitionTime`, relocates, shouts the phase name and may summon.
- **Better than Neon White (the "solve it" layer):** a phase can be **shielded while its minions stand** (`bShieldedWhileMinionsAlive`), and minions can be **stitched back up** after `ReviveDelay` (`bReviveMinions`). That is the hook for the Mob Boss's "name the inside man" rule later: the shield condition becomes "the right goon is dead".
- **Attacks are data** (`FNoirBossAttack`): AimedBurst, Fan, Ring, Spiral, Curtain, Summon, Charge (touching it kills), Relocate.
- **Bullet hell (Taylor, 2026-12-05: "bunch of bullets go out in a circle... run and jump and dodge... phase 2 goes crazy"):** Fan, Ring and Curtain repeat `Waves` times (`WaveInterval` apart; rings turn `WaveYawStep` per wave so the gaps move). Spiral fires `Arms` streams turning `SpinDegrees` per shot. Curtain is a wall toward the player with one hole (`GapWidth`; 0 = no hole). `Height` sets what the player must do: Chest (cover or jump), Low (jump, 35 cm), High (slide under, 140 cm), Alternate (low/high per wave or shot). Boss bullets never block each other. Every attack is telegraphed: the sprite flashes `WindupColor` for `Windup` seconds. A phase's `Tempo` scales windups and recoveries. Order is a loop or random (never the same twice in a row).
- Killing it **completes the level** after `DefeatDelay` (`bCompleteLevelOnDefeat`): it calls `ANoirGameMode::TryCompleteLevel`, so normal counted enemies in the same level still have to die first. Minions should use enemy data with `bCountsTowardClear` off.
- Dying mid-fight reloads the level as usual (the player has `MaxHits` hits, Taylor 2026-12-05), so the boss starts over.
- Boss arena card pickups respawn (`bRespawns`, 4 s) in `L_BossTest`, so you never run dry mid-fight (Claude's default; normal levels keep hand-placed, non-respawning pickups).

## Owner and contract
- `ANoirBoss` owns the fight: state (Dormant, Intro, Fighting, PhaseTransition, Defeated), hits left, phase, current attack, minions. Events: `OnStateChanged`, `OnHit(HitsLeft, Total)`, `OnPhaseChanged`; Blueprint hooks `OnAttackWindup`, `OnAttack`, `OnShieldBlocked`, `OnDefeated` for art and sound polish.
- `UNoirBossData` (`DA_Boss_*`) is the boss type: name, title, hits, phases and attack lists, minion class and data, bullets, flipbooks, colours, effects, sounds, bar widget class. A new boss is a new data asset plus a `BP_` child of `ANoirBoss` for its art.
- `ANoirBossArena` owns the trigger and the points (`BossPoints`, `MinionPoints`, drag the diamond handles in the viewport). Set the boss's `Arena` to it. With no arena the fight starts with the run and the boss stays put.
- `UNoirBossBarWidget` only reads the boss. Restyle with a `WBP_` child: `TitleText`, `NameText`, `Segments` (horizontal box), `PhaseText`, `ShieldText`; set it as the data's `BarWidgetClass`.
- Bullets are `ANoirEnemyProjectile` (owner = boss, so they never hit it). Minions are ordinary `ANoirEnemy` actors spawned with `MinionData`.

## Files and assets
- C++: `Source/GameOff24/Public/NoirBoss.h`, `NoirBossData.h`, `NoirBossArena.h`, `NoirBossBarWidget.h` (+ `Private/*.cpp`), test `Private/Tests/NoirBossTests.cpp`.
- Assets (made by `Tools/Setup/noir_boss_setup.py`): `/Game/BPS/Bosses/BP_NoirBoss`, `BP_NoirBossArena`, `DA_Boss_Coroner`, `DA_Enemy_Stitch`, `BP_NoirBossBullet` + `M_BossBullet` (red unlit boss bullets, scale 0.28), `M_Greybox` / `M_GreyboxFloor` (greybox walls 0.35, floors 0.08); test map `/Game/Levels/Test/L_BossTest`.

## Prototype: The Coroner (`DA_Boss_Coroner`)
9 hits, placeholder art (the gunman flipbooks, 1.7x).
1. **On the slab** (9-7): aimed bursts, a double ring, a 2-arm spiral, a double fan; moves when hit.
2. **Shielded by his dead** (6-4), the crazy one (random order, 15% faster): 4-arm spiral alternating low/high (jump, slide), 5 alternating rings, 4 curtains with a hole, triple fans, summons. Summons 3 stitched corpses on entry and shields behind them; dead ones get back up after 6 s.
3. **Last cut** (3-1, 20% faster, random order): curtains with no hole alternating low/high (jump, slide, jump), 3-arm reverse spiral, triple rings, 5-round burst, charge, summon.

`L_BossTest`: a greybox morgue (flat cubes: 40 m room, 9 m walls, a raised slab at the far end, low morgue tables, two wall-run panels, a corridor in), B&W post process copied from `L_0-0`, eight respawning card pickups. Taylor replaces the cubes with drawn planes.

## Required validation
Build, `Automation RunTests NoirRunner`, run the setup script, then the PIE test (screenshots `01_corridor` .. `10_level_complete`). Feel needs a hand-played run.

## Open issues
- Placeholder art and no sounds; the shield is a blue tint on the sprite.
- L_BossTest look (2026-12-05): the arena uses **fixed exposure** (manual, bias -1) in its post-process volume, a sun at pitch -30 and sky light 3. With L_0-0's auto (histogram) exposure the open sky swung the arena between all white and all black. Real levels still use auto exposure; if a real boss level washes out the same way, copy this. Hands read dark on the dark floor; fine for a greybox.
- Boss bullets are small at range (red dots in the ring shot). Bigger or a trail if they are hard to dodge in a hand-played run.
- Charge contact is one hit now (players have 4, Taylor 2026-12-05), not a kill. Tune or drop it from phase 3 after a hand-played run.
- The Mob Boss "right goon" shield needs the case system (PR #12) to say which goon is the inside man.

## Log
### 2026-12-05: boss framework + The Coroner prototype (Claude, for Taylor)
