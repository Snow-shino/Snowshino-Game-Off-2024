# Weapon cards

## Status and evidence
Source present, compiled, scripted-PIE verified in `L_MoveTest` (2026-12-03): pickup, ammo, burn-away and every ability. **Damage to enemies not verified.** HUD not bound. `HotHands` flipbook is empty, waiting for Taylor's art.

## The four weapons (Taylor, 2026-12-05)

| Card | Left click (ammo) | Right click (one use, then burns) |
|---|---|---|
| Tommy Gun | Hold to fire, 40 rounds. On the ground running and gunning is normal. **In the air the recoil pushes you away from where you aim**; shoot behind you (opposite the way you fly) and you also get lifted, and you fall slowly while the trigger is held, so you can fly backward while sweeping fire left and right. | Rapid-fire burst (placeholder: Taylor hasn't decided) |
| Brass Knuckles | 8 punches, each a little dash forward | Ground slam: in the air you slam straight down; on impact a ring rushes out along the floor, enemies inside take damage, the camera dips |
| Switchblade | Stab | Big straight-line dash where you look (no gravity for 0.24 s), stabbing through enemies on the path |
| Revolver | 6 shots | Double jump |

All of it is data on the card, so new weapons are a new `DA_Card_*` plus numbers: `AttackMovement` (`LungeSpeed`, `LungeDuration`, `AirRecoilSpeed`, `GroundRecoilSpeed`, `RecoilMaxHorizontalSpeed`, `BackwardFireLift`, `MaxLiftSpeed`, `HoverMaxFallSpeed`), `Dash` (`Duration`, `ExitSpeedFraction`, `MaxPitchZ`, `HitRadius`), and for slams `SlamEffectClass` (default `ANoirInkSlamEffect`), `SlamCameraKick`, `SlamImpulse`. The tuning lives in [Tools/Setup/noir_weapon_setup.py](../../Tools/Setup/noir_weapon_setup.py), which writes it into the assets.

## Ground-slam ink effect (Taylor, 2026-12-05)
"Way cooler": stylized, almost vector-art ink splotch explosions with an epic ripple; Knuckles theme colour is green, so black, white and green. `ANoirInkSlamEffect` (spawned at the impact, radius = slam radius):
- 3 ripple rings (green, white, green) racing out along the floor, thinning and breaking up
- a white impact flash, a black ink splat under you with a green rim, 8 splats riding the ripple
- an upright "crown" of 7 ink splashes around you and 18 flying ink drops
- camera dip + FOV punch (`ANoirCharacter::AddCameraImpact`)
- optional Niagara layer `NS_InkSlam` (copy of `NS_GroundSlam`), colour pushed to `User.Color` / `User.InkColor` if exposed
Every piece is a flat plane with `M_FX_Ink`: a signed-distance texture thresholded at `Edge` with an `OutlineWidth` band, so edges are crisp at any size and pieces "dry" by raising `Edge`. All are CustomDepth stencil 1, so the B&W pass keeps the green. Assets in `/Game/Niagra/InkSlam/` from [Tools/Setup/noir_slam_fx_setup.py](../../Tools/Setup/noir_slam_fx_setup.py); textures drawn by [Tools/Art/gen_ink_fx.py](../../Tools/Art/gen_ink_fx.py) (sources `AssetArtwork/FX/InkSlam/`). Swap the textures for hand-drawn ones (same SDF convention: 0.5 grey = edge) or retune counts and colours on a Blueprint child.

## Owner and contract
- Design (Taylor, 2026-12-03): cards are the only resource. A card gives a weapon and an ability: Revolver = double jump, Brass Knuckles = ground slam, Switchblade = dash, Tommy Gun = rapid fire, fists/cigar = none. Spend it **either** by attacking with its limited ammo **or** by using the ability once; then it burns away and you're back to the cigar (or the next card you carry).
- `UNoirCardComponent` owns held cards, runtime ammo, attacks (hitscan, melee sweep or projectile), abilities, swap and the burn. Events: `OnCardsChanged`, `OnAttack`, `OnAbilityUsed`, `OnBurnStarted/Finished`, `OnSlamLanded`, `OnDashStarted/Ended`. The movement math is static and unit tested (`ComputeRecoilVelocity`, `ComputeLungeVelocity`, `ComputeDashDirection`, tests `NoirRunner.Weapons.*`).
- `UNoirCardData` (`DA_Card_*`) is static data only: ammo, fire rate, damage, ability and strength, flipbooks, sprite, sounds, tutorial text.
- `ANoirCardPickup` finds a `UNoirCardComponent` on whoever touches it. Pickups are hand-placed and don't respawn in normal levels.
- Burn: `M_SpriteBurn` `Burn` parameter 0 → 1 on the hands while `HotHands` plays.

## Files and assets
- `Source/GameOff24/*/NoirCardComponent.*`, `NoirCardData.h`, `NoirCardPickup.*`, `NoirInkSlamEffect.*`
- Tests: `Source/GameOff24/Private/Tests/NoirWeaponTests.cpp`, [Tools/Tests/noir_weapons_pie_test.py](../../Tools/Tests/noir_weapons_pie_test.py) (L_RunTest)
- `/Game/BPS/Player/Cards/DA_Card_Cigar|Revolver|BrassKnuckles|Switchblade|TommyGun` (ammo Revolver 6, Brass Knuckles 8, Switchblade 10, Tommy Gun 40 after `noir_weapon_setup.py`; cigar unlimited)
- `/Game/BPS/Player/BP_CardPickup`, `/Game/Mats/Burn/M_SpriteBurn`
- Old system (still used by real levels): `/Game/BPS/Weapons/` `DA_*`, `E_AbilityType`, `PBP_PickupAbility*`

## Required validation
For each card in `L_MoveTest`, with screenshots: pick up → attack until empty → burn → cigar; pick up again → ability → burn → cigar. Enemy takes damage and dies. Burn reads clearly at 1280×720.

## Open issues
- Attacks use `ApplyPointDamage`; `CBP_Enemy` listens to `AnyDamage`, so damage should arrive, but it hasn't been tested.
- HUD widgets (`AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`) still read `CBP_Player`.

## Log
### 2026-12-05: the four weapons reworked (Claude)
Taylor's spec above. Tommy gun air recoil + hover, knuckle punch lunge, slam ring (`ANoirShockwaveRing`, engine cubes until there is art) and camera dip, straight-line knife dash with stab-through, revolver 6 shots. PC run 2026-12-05: build PASS, automation 9/9 PASS, `noir_weapons_pie_test.py` 17/17 PASS in L_RunTest (Tommy gun backward fire 1182 cm vs 771 cm baseline, slowest fall -120 cm/s; slam ring killed an enemy 300 cm away; knife dash 1001 cm, 0 cm height wobble; revolver double jump +352 cm). A standing punch only moved 21 cm because ground braking ate it, so `LungeDuration` (0.12 s) now holds the punch speed briefly.

### 2026-12-03: cards built and tested by script (Claude)
Revolver 10 shots → burn → cigar; Dash, Slam, Rapid Fire and Double Jump each burn the card and return to the cigar. Screenshots `Saved/ClaudeTransfer/screens/05–08`.
