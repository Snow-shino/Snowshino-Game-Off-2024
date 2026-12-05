# HUD

## Status and evidence
Existing widgets. HUD appears in all 11 levels in 5.8 (time, enemy count, ammo, menu button; 2026-12-03 smoke test). Not bound to the new player.

## Owner and contract
Presentation only. Widgets read from the owners ([ARCHITECTURE.md](../ARCHITECTURE.md)) and request actions; they never own the timer, ammo, cards, enemy count or clues.

## Files and assets
`/Game/BPS/Widgets/`: `WBP_Hud`, `WBP_Timer`, `WBP_EnemyCount`, `AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`, `WBP_ClueHUD`, `WBP_StartLevel`, `WBP_TutorialPickups`, `BP_TutorialSlide`, `TBP_SlideTut`.

## Required validation
MVFS first ([AGENT_PROTOCOL.md](../AGENT_PROTOCOL.md#minimum-viable-feature-specification-mvfs)). PIE screenshot at 1280×720 with each state: cigar only, card held with ammo, burning, out of ammo.

## Open issues
- `AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay` read `CBP_Player`; rebind to `UNoirCardComponent` events (`OnCardsChanged`, `OnAttack`, `OnBurnStarted/Finished`).

## Log
### 2026-12-04: pillar created; widgets not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
