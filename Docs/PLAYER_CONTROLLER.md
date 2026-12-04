# New player controller (C++ `ANoirCharacter`)

Started 2026-12-03 at Taylor's request: rebuild the player with awesome-feeling movement, in C++ (Taylor approved a C++ module), alongside the old `CBP_Player` so levels can be moved over one at a time.

## Design (Taylor's rules)

- **Base moves, always available:** single jump (with coyote time), slide (hold crouch), wall run (+ wall jump). No resource meter.
- **Weapon cards are the resources.** Picking up a card gives you its weapon *and* its ability. Two ways to spend it:
  - **Attack (left click)** with its limited ammo. When the ammo runs out the card burns away.
  - **Ability (right click)**: one use, then the card burns away.
  - After the burn you're back to the **cigar** (unarmed). If you still carry another card, it comes back up.
- Card → ability (same mapping as the old `E_AbilityType`): Revolver = Double Jump, Brass Knuckles = Ground Slam, Switchblade = Dash/Lunge, Tommy Gun = Rapid Fire burst, Fists/cigar = none.
- **Pickups are hand-placed** and don't respawn in normal levels (strategy like Neon White). Enemies must be cleared to progress (unchanged, `GM_Runner`).
- **Burn-away:** the weapon flipbook dissolves (material parameter `Burn` 0 → 1) while the `HotHands` flipbook (hands shaking, "it's hot") plays underneath.
- **Speed jump (2026-12-04, Taylor):** the faster you move, the higher and farther you jump. From `SpeedJumpStartSpeed` (700) to `SpeedJumpFullSpeed` (1600) it adds up to `SpeedJumpMaxExtraUp` (250 cm/s) upward and `SpeedJumpMaxForwardBoost` (15%) forward, capped at `SpeedJumpMaxHorizontalSpeed`. It stacks with the slope boost. Test: `NoirRunner.Movement.SpeedJumpScalesWithSpeed`.
- **Steep-slope jump fix:** jumping while running up a ramp keeps the uphill speed, so you get full air. Covered by automation test `NoirRunner.Movement.SlopeJumpKeepsUphillSpeed`.

## Code (`Source/GameOff24/`)

| Class | Owns |
|---|---|
| `ANoirCharacter` | Camera, `Hands` + `HotHands` flipbooks, Enhanced Input bindings, coyote jump, speed FOV, wall-run camera tilt |
| `UNoirMovementComponent` | Slide, wall run / wall jump, slope-jump boost, landing momentum grace. Every tuning value is under **Noir** on the Character Movement component |
| `UNoirCardComponent` | Held cards, runtime ammo, attack (hitscan, melee sweep, or `ProjectileClass` such as `BP_Bullet`), abilities, swap, burn |
| `UNoirCardData` | One Data Asset per card (`DA_Card_*`): ammo, fire rate, damage, ability + strength, flipbooks, sprite, sounds, tutorial text. **Static data only**, ammo lives in the component |
| `ANoirCardPickup` | Card in the level. Finds `UNoirCardComponent` on whoever touched it (no cast to a player class). `OnPickedUp` event for sounds / tutorial card |

Events for sounds, effects and HUD (bind in Blueprint): movement `OnSlideStarted/Ended`, `OnWallRunStarted/Ended`, `OnWallJumped`; cards `OnCardsChanged`, `OnAttack`, `OnAbilityUsed`, `OnBurnStarted/Finished`, `OnSlamLanded` (play `NS_GroundSlam` there).

## Assets (made in the editor)

- `Content/BPS/Player/BP_NoirPlayer`: child of `ANoirCharacter`. Inputs set to `IMC_Default`, `IA_Move`, `IA_Look`, `IA_Jump`, `IA_Crouch` (slide), `IA_Shoot`, `IA_Ability`, `IA_WeaponSwap`. Cigar card = `DA_Card_Cigar`.
- `Content/BPS/Player/Cards/DA_Card_*`: Cigar, Revolver, BrassKnuckles, Switchblade, TommyGun, copied from the old `DA_*` weapons.
- `Content/BPS/Player/BP_CardPickup` (+ tutorial variant via `bShowTutorial`).
- `Content/Mats/Burn/M_SpriteBurn`: masked sprite material with a `Burn` scalar and glowing edge; set on `Hands`.
- `Content/Levels/Test/L_MoveTest`: ramps (15°–44°), wall-run walls, cards, enemies. Uses a game mode override with `BP_NoirPlayer`.

## Known gaps

- `GM_Runner`, `BP_Clues` and the old pickups cast to `CBP_Player`; with `BP_NoirPlayer` those casts fail (clue HUD, end-of-level stop). Move them to the new player (or an interface) when a real level switches over.
- HUD widgets (`AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`) still read `CBP_Player`; rebind them to `UNoirCardComponent` events.
- Single-player only: the movement modes are not network-predicted.

## Status

See the bottom of this file for the latest verified state (compile, tests, PIE).

### 2026-12-03: built, assets made, PIE-verified (branch `claude/project-thread-041x02`)

- **C++ build:** `GameOff24Editor Win64 Development` builds with no errors or warnings (VS 2022 14.44 toolchain). No code changes were needed.
- **Automation tests:** `NoirRunner.Movement.SlopeJumpKeepsUphillSpeed` PASS, `NoirRunner.Movement.WallRunSurface` PASS.
- **Blueprints:** `-run=CompileAllBlueprints`: 0 errors, 0 warnings. (The commandlet exits 1 only because of the existing `GameFeatureData` asset-manager error.)
- **Assets made (Unreal Python):**
  - `Content/BPS/Player/Cards/DA_Card_Cigar|Revolver|BrassKnuckles|Switchblade|TommyGun`: names, flipbooks, sprite, thumbnail, sound, tutorial text, melee/auto flags and ammo (`AddedAmmo`) copied from the old `DA_*`. Ammo: Revolver 10, Brass Knuckles 10, Switchblade 10, Tommy Gun 30, cigar unlimited. Melee range 200 cm. Ability per the mapping above.
  - `Content/Mats/Burn/M_SpriteBurn`: lit, masked, two-sided sprite material like `MaskedLitSpriteMaterial` (clip 0.333, `SpriteTexture` × vertex colour, Metallic 1 / Roughness 0 like the Paper2D default). `Burn` 0–1 dissolves with UV-space noise; ember edge via `EdgeColor`, `EdgeIntensity`, `EdgeWidth`, `NoiseScale`.
  - `Content/BPS/Player/BP_NoirPlayer`: inputs from `Content/BPS/IA`, cigar card, `M_SpriteBurn` on `Hands`/`HotHands`, arm placement copied from `CBP_Player` (camera-relative 50, 30, −20, yaw 90, scale 0.0475). `HotHandsFlipbook` left empty for Taylor's art.
  - `Content/BPS/Player/BP_CardPickup`: sprite placement copied from `PBP_PickupAbility` (z 100, scale 0.26).
  - `Content/Levels/Test/L_MoveTest` + `GM_NoirTest` (child of `GM_Runner`, pawn `BP_NoirPlayer`): ramps 15/30/40/44° (2000 long), two in-line wall-run walls with a 600 gap plus a parallel wall, a 300-high coyote ledge, one pickup per card, three `CBP_Enemy`.
- **PIE (scripted, `Tools/Tests/noir_player_pie_test.py`): 16/16 PASS.**
  - Spawns as `BP_NoirPlayer_C` with `GM_NoirTest_C`; walks 806 cm/s.
  - Jump clearance above the surface at 900 cm/s: flat 158 cm, 30° 165 cm, 40° 171 cm, 44° 174 cm. Same 40° jump with the slope fix off: 14 cm. So steep-ramp jumps keep full air.
  - Slide 900 → 1414 cm/s; wall run starts and holds 1.5 s; wall jump pushes off the wall (vel 1207, −637, 680); coyote jump works 0.05 s after the ledge and is refused at 0.3 s.
  - Revolver pickup (10 ammo) → 10 shots → burn → cigar. Abilities: Dash, Slam, Rapid Fire and Double Jump each burn the card and return to the cigar.

### 2026-12-04: speed jump verified

- **C++ build:** PASS (built with `-NoHotReloadFromIDE`, because another project's editor was holding the shared engine's Live Coding lock).
- **Automation tests:** 3/3 PASS (`SlopeJumpKeepsUphillSpeed`, `SpeedJumpScalesWithSpeed`, `WallRunSurface`).
- **PIE (`Tools/Tests/noir_player_pie_test.py`): 19/19 PASS.** All the earlier checks still pass. Flat-ground jumps:

  | Takeoff | Speed (cm/s) | Up speed (cm/s) | Apex (cm) | Distance (cm) |
  |---|---|---|---|---|
  | Standing | 0 | 663 | 156 | 0 |
  | Running | 900 | 716 | 182 | 907 |
  | Slide-jump | 1415 | 863 | 300 | 1832 |

  On the 40° ramp at 900 cm/s you clear 196 cm above the ramp (the 44° ramp gives 200 cm). With the slope fix off it is 14 cm.
- **Screenshots:** `Saved/ClaudeTransfer/screens/02_speedjump_run.png`, `02_speedjump_slide.png`.

- **Not verified yet:** damage to `CBP_Enemy` (attacks use `ApplyPointDamage`; `CBP_Enemy` listens to `AnyDamage`, so it should work), how it feels with mouse and keyboard, HUD (still bound to `CBP_Player`).
