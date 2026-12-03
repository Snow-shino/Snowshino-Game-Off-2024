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
