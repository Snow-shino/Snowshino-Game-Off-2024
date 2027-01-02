# Enemies

## Jam firing lanes, 2027-01-02

Taylor requested enemy pressure while preserving speed. This pass changes one existing guard per map. Actor locations, cards, clues and exits are unchanged.

| Level | Guard in Unreal cm | PIE observation |
| --- | --- | --- |
| L_0-3 | (610, -20200, -1125) | Sniper round measured 6000 cm/s. 3/3 revolver kills. |
| L_1-0 | (-730, -9075, -4835) | The front Strafer fired three times but travelled 0 cm. Replaced with a Typewriter. Four shots observed within 0.6 s at 15 m. 5/5 revolver kills. |
| L_1-1 | (610, -20200, -1125) | Typewriter fired four rounds within 0.6 s. 3/3 revolver kills. |

Editor build PASS. Tools/Tests/noir_level_pie_test.py initial L_1-0 movement FAIL 11/12, final three maps PASS 12/12 each, including the completion event. [PIE screenshots including the rejected placement](https://drive.google.com/file/d/1fJk9vEzuzWGW-FJvwvUEPaP5BEPysewC/view). Logs under Saved/AstraQA/Pressure0-3, Pressure1-0, Pressure10B and Pressure1-1. The test teleports an invulnerable pawn into a firing lane, supplies revolver cards and checks one exit. Unassisted traversal, balance, the second L_1-0 exit and repackaging NOT RUN.

## L_0-2 burst lane, 2027-01-02

Taylor requested more pressure from jam enemies. The second guard at (-940, -9905, -4020) cm uses the existing Typewriter. Its delayed four-round burst covers the checkerboard approach. The first single-shot enemy, pickups and exit are unchanged.

Editor build PASS. noir_level_pie_test.py L_0-2 PASS 12/12. From 15 m the test saw four distinct projectiles owned by this guard within 0.6 s. The revolver killed all four enemies without fallback damage. The clue and completion event registered. [PIE screenshots](https://drive.google.com/file/d/1ps_VZaTwyEusz8zYaERF9vVpEdBczaln/view). Teleports and invulnerability were enabled. Unassisted traversal, difficulty and a new package NOT RUN.

## Welcome Wagon gallery, 2027-01-01

Taylor requested pressure in the jam levels. L_0-1 uses DA_Enemy_Strafer on the existing regular enemy at (-330, 5085, -2670) cm. The opening gunman and three suspect bindings are unchanged. The gallery introduces lateral movement where the player has space to dodge.

Editor build PASS. noir_case_level_pie_test.py PASS 10/10. The mover travelled 288.4 cm from the first observation and fired an owned projectile. The clue exposed Rattling Pete, both innocents survived and the case closed. Scripted teleports, invulnerability and three direct damage fallbacks mean combat balance and unassisted shooting remain NOT RUN. [Six PIE screenshots](https://drive.google.com/file/d/1nlLt7kRwvXQcRr7CXlWBnrxbpHpR_WM3/view). The existing Win64 playtest package predates this change.

## Hostile rounds

2027-01-01. The four Fire cel centers in local pixels are Gunman (159, 123), Strafer (179, 131), Typewriter (157, 131) and Sniper (158, 106). Run `noir_demon_art.py muzzles` to update the data assets alone. The launch point is 2 cm in front of the sprite. The ink layers face the camera independently of the collision sphere. Boss actors retain their custom bullet mesh.

PASS UE 5.8 build and muzzle import. Enemy PIE 11/11 and run flow 13/13 before widening the rim. Rebuild PASS and case PIE 19/19 with the wider rim. The exposed killer's projectile reduced health from four hits to three. [Gameplay captures](https://drive.google.com/file/d/10M1cufYnNR9fXiycO3gpdzLjVwNpIzoS/view?usp=drivesdk). Boss play and hand play NOT RUN.

Taylor requested ink bullets from the weapon barrel. ANoirEnemy owns the launch point and ANoirEnemyProjectile owns the moving visual. Use the slam's /Game/Niagra/InkSlam/M_FX_Ink and T_FX_InkDrop for the hostile round. The red rim and white core indicate danger. Use the fire cel's barrel center for each demon. Keep the existing hit volume, flight, impacts and boss projectile appearance. Test barrel alignment, flight direction, player damage and the four-shot burst in PIE.

## Forward-facing demons, 2027-01-01

Taylor approved the four demon designs and requested shots aimed at the player. Astra's animation pass uses the [early Disney model sheet](https://www.acmi.net.au/works/119139--mickey-mouse-model-sheet/) for weight, anticipation and rebound. Keep feet planted, lower the shoulders into the aim, expose the barrel, flash on the projectile frame and kick back before settling. The designs use Noir Runner's own silhouettes.

ANoirEnemy owns the player-facing plane, wind-up and firing. UNoirEnemyData supplies the idle, aim and fire flipbooks in /Game/BPS/Enemies/Demons. The source is AssetArtwork/Enemies/Demons.png. Keep the existing suspect tint, wind-up warning, lead, spread and collision. Fall back to the existing animation for enemies without an aim book. Verify the four types, each burst, their muzzle alignment and case behavior with the enemy and case tests.

## Status and evidence
UE 5.8 Win64 editor build and atlas import PASS. L_RunTest enemy PIE PASS 9/9. All four types showed aim and fire poses and each fired a projectile toward the stationary player. The Typewriter fired four shots within 0.6 s. Physical play NOT RUN.

L_CaseTest PIE PASS 18/18. The original overview was occluded by a gunman. The revised check watches for a projectile owned by the exposed killer from a clear lane. [15 in-game captures](https://drive.google.com/file/d/1MV_kTUccKFB6cyXgXrZ5vYTat73PCAJb/view?usp=drivesdk).

## Owner and contract
- `ANoirEnemy` and `UNoirHealthComponent` own attacks, damage and death for `BP_NoirEnemy`. The four DA_Enemy assets in `/Game/BPS/Enemies` supply tuning. `ANoirEnemyProjectile` handles bullets.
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

Greybox levels pick a type per enemy (`kind=` in `Tools/Setup/greybox/*.py`). Run `Tools/Setup/noir_demon_art.py` last after any enemy setup scripts. It imports the transparent PhotoCraft atlas, builds 16 sprites and 12 flipbooks, and binds the four data assets. At 24 fps the shot holds the flash for two frames, recoil for three and the aim pose for two. The burst restarts this sequence on each projectile. [Atlas](https://drive.google.com/file/d/1Pgz-q2X-r76uJYH_pYZnqB15IMZhB-OX/view?usp=drivesdk).
