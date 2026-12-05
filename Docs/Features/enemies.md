# Enemies

## Status and evidence
Existing Blueprint system from the 2024 game. Not inspected since the 5.8 upgrade; Blueprints compile (0 errors, 2026-12-03). No enemy behaviour has been tested in 5.8.

## Owner and contract
- `CBP_Enemy` (base, `/Game/BPS/CBP_Enemy`) owns enemy health, death and attacks; data in `/Game/BPS/Enemies/DA_Enemies`; enemy bullets `/Game/BPS/Weapons/BP_EnemyBullet`.
- Takes damage through `AnyDamage` (from the 2026-12-03 player notes; confirm in the graph).
- Design (Taylor, 2026-12-03): enemies must be cleared to finish a level.

## Files and assets
`/Game/BPS/CBP_Enemy`, `/Game/BPS/PBP_Character`, `/Game/BPS/Enemies/`, art `/Game/assets/enemies/`.

## Required validation
In PIE with screenshots: enemy attacks the player; each weapon card kills it; the enemy count goes down; the finish opens when it reaches 0.

## Open issues
- Damage from the new C++ player not tested.
- How the game mode counts enemies is not documented yet; record it here when inspected.

## Log
### 2026-12-04: pillar created from asset names and earlier notes; graphs not opened (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
