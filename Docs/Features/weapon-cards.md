# Weapon cards

## Status and evidence
Source present, compiled, scripted-PIE verified in `L_MoveTest` (2026-12-03): pickup, ammo, burn-away and every ability. **Damage to enemies not verified.** HUD not bound. `HotHands` flipbook is empty, waiting for Taylor's art.

## Owner and contract
- Design (Taylor, 2026-12-03): cards are the only resource. A card gives a weapon and an ability: Revolver = double jump, Brass Knuckles = ground slam, Switchblade = dash, Tommy Gun = rapid fire, fists/cigar = none. Spend it **either** by attacking with its limited ammo **or** by using the ability once; then it burns away and you're back to the cigar (or the next card you carry).
- `UNoirCardComponent` owns held cards, runtime ammo, attacks (hitscan, melee sweep or projectile), abilities, swap and the burn. Events: `OnCardsChanged`, `OnAttack`, `OnAbilityUsed`, `OnBurnStarted/Finished`, `OnSlamLanded`.
- `UNoirCardData` (`DA_Card_*`) is static data only: ammo, fire rate, damage, ability and strength, flipbooks, sprite, sounds, tutorial text.
- `ANoirCardPickup` finds a `UNoirCardComponent` on whoever touches it. Pickups are hand-placed and don't respawn in normal levels.
- Burn: `M_SpriteBurn` `Burn` parameter 0 → 1 on the hands while `HotHands` plays.

## Files and assets
- `Source/GameOff24/*/NoirCardComponent.*`, `NoirCardData.h`, `NoirCardPickup.*`
- `/Game/BPS/Player/Cards/DA_Card_Cigar|Revolver|BrassKnuckles|Switchblade|TommyGun` (ammo 10/10/10/30, cigar unlimited)
- `/Game/BPS/Player/BP_CardPickup`, `/Game/Mats/Burn/M_SpriteBurn`
- Old system (still used by real levels): `/Game/BPS/Weapons/` `DA_*`, `E_AbilityType`, `PBP_PickupAbility*`

## Required validation
For each card in `L_MoveTest`, with screenshots: pick up → attack until empty → burn → cigar; pick up again → ability → burn → cigar. Enemy takes damage and dies. Burn reads clearly at 1280×720.

## Open issues
- Attacks use `ApplyPointDamage`; `CBP_Enemy` listens to `AnyDamage`, so damage should arrive, but it hasn't been tested.
- HUD widgets (`AmmoCount`, `WBP_WeaponCard`, `WBP_WeaponDisplay`) still read `CBP_Player`.

## Log
### 2026-12-03: cards built and tested by script (Claude)
Revolver 10 shots → burn → cigar; Dash, Slam, Rapid Fire and Double Jump each burn the card and return to the cigar. Screenshots `Saved/ClaudeTransfer/screens/05–08`.
