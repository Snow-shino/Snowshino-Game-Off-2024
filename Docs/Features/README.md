# Feature pillars

One doc per system. **Read the affected pillar before any feature work, and update it in the same commit**: actual C++ / Blueprint / `/Game/` asset paths, owner, inputs and outputs, tests run with PASS / FAIL / NOT RUN and screenshots, status and open issues. Add a dated section (`## 2026-12-04: what changed`) for each piece of work and for each decision Taylor makes (name and date). Pillar text is design intent unless backed by recorded evidence.

- [Player movement](player-movement.md) — run, jump, slide, wall run, camera, hands
- [Weapon cards](weapon-cards.md) — cards, ammo, abilities, burn-away, pickups
- [Enemies](enemies.md)
- [Run flow](run-flow.md) — game mode, enemy count, timer, finish, leaderboard
- [Clues](clues.md)
- [Cases](cases.md) — solve the murder: suspects, hints, closed / cold (story: [STORY.md](../STORY.md))
- [Bosses](bosses.md) — boss fights, phases, attacks, arena, bottom-of-screen health bar
- [HUD](hud.md)
- [Menus](menus.md) — main menu, level select, pause
- [Levels](levels.md)
- [Look](look.md) — toon / posterize / Kuwahara / outline, materials, effects
- [Audio](audio.md)

Other design docs: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md) (C++ run flow, enemies, clues, UI), [PLAYER_CONTROLLER.md](../PLAYER_CONTROLLER.md) (the new C++ player in full), [UPGRADE_5_8.md](../UPGRADE_5_8.md).

## Template for a new pillar

```markdown
# <System>

## Status and evidence
<One line: approved design / source present / compiled / editor verified / PIE verified, with the date and where the evidence is.>

## Owner and contract
<The one owner; what it decides; who reads it and how (events, interface).>

## Files and assets
<C++ files, /Game/ paths.>

## Required validation
<What to run and look at before calling it done; screenshots to capture.>

## Open issues

## Log
### YYYY-MM-DD: <what changed> (<who>)
```
