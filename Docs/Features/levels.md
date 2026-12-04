# Levels

## Status and evidence
11 levels load and run 30 s in 5.8 with no input: smoke test 11/11 PASS 2026-12-03 (`Saved/UpgradeTest/contact_sheet.png`). Not played through. All use the old player.

## Contents
| Level | Notes |
|---|---|
| `/Game/Levels/L_prototype` | Default and editor startup map |
| `/Game/Levels/Ch0/L_0-0` … `L_0-3` | Tutorial chapter |
| `/Game/Levels/Ch1/L_1-0` … `L_1-5` | Chapter 1 |
| `/Game/Levels/Test/L_MoveTest` | Test level for the new player (not part of the game) |

## Rules
- Pickups (cards) are placed by hand and don't respawn (Taylor, 2026-12-03). The route through them is the strategy.
- Level Blueprints hold only level-specific triggers.
- A level uses one player (old or new); record here when a level switches to `BP_NoirPlayer`.

## Required validation
Smoke test (load + 30 s, screenshot) for every level after engine or shared-Blueprint changes; full run start → finish with screenshots for any level you change.

## Log
### 2026-12-04: pillar created (Claude)
