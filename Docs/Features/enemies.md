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

### 2026-12-05: tougher enemy types (Claude, for Taylor: "make the enemies a little hard too", they only stood still)
Taylor's words: "make the enemies a little hard too. They could just hold still, so then you could just run up to them." Agreed with the game-systems thread: this thread owns the change to `ANoirEnemy`.

New `UNoirEnemyData` fields (all off by default, so an enemy without them behaves as before):
- **Shooting:** `ShotsPerBurst`, `BurstInterval`, `SpreadDegrees`; `WindUpTime` + `WindUpColor`: the sprite flashes red this long before each shot (and `OnWindUp` fires for Blueprint sound/flash), so harder enemies stay readable. `AimLead` (already there) leads shots.
- **Movement:** `StrafeDistance` (cm from the placed spot), `StrafeSpeed`, `bStrafeWhileShooting`: once it has seen you it sidesteps across your line of fire, turns at the range limit, at walls, and at ledges (it never walks off a floor).

Types (`Tools/Setup/noir_enemy_types_setup.py`, copies of `DA_Enemy_Gunman` with other numbers; placeholders to tune):

| Asset | Does | Numbers |
|---|---|---|
| `DA_Enemy_Gunman` | stands still (now leads shots a little, flashes before firing) | aim lead 0.35, wind-up 0.25 s |
| `DA_Enemy_Strafer` | sidesteps, stops to shoot | ±3.5 m at 4.2 m/s, fire every 1.3 s, lead 0.5 |
| `DA_Enemy_Typewriter` | 4-round bursts with spread | burst every 2.2 s, 0.45 s wind-up |
| `DA_Enemy_Sniper` | long range, fast bullet, full lead | 90 m sight, 60 m/s bullet, 0.7 s wind-up |

All use the gunman sprite until Taylor draws them. Greybox levels pick a type per enemy (`kind=` in `Tools/Setup/greybox/*.py`). Status: source written, NOT compiled yet.
