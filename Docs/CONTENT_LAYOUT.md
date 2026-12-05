# Content layout

Where assets live, and where new ones go. Keep everything in these folders; never at the `/Game` root.

| Folder | What's in it |
|---|---|
| `Content/BPS/` | Gameplay Blueprints: `GM_Runner`, `PC_Player`, old player `CBP_Player`, `CBP_Enemy`, `PBP_Character`, `BPFL_Runner` |
| `Content/BPS/Player/` | New player `BP_NoirPlayer`, `BP_CardPickup`; `Cards/DA_Card_*` |
| `Content/BPS/Enemies/` | Enemy data (`DA_Enemies`) |
| `Content/BPS/Clues/` | `BP_Clues`, `PDA_Clues`, `DA_Clue_*` |
| `Content/BPS/Goal/` | `BP_FinishLine`, `DT_LevelName`, `St_Leaderboard` |
| `Content/BPS/IA/` | `IMC_Default` and `Actions/IA_*` (Move, Look, Jump, Crouch, Sprint, Shoot, Ability, WeaponSwap, StartGame) |
| `Content/BPS/Weapons/` | Old player's weapons (`DA_*`, `E_WeaponType`, `E_AbilityType`), bullets `BP_Bullet` / `BP_EnemyBullet`, old pickups `PBP_PickupAbility*` |
| `Content/BPS/Widgets/` | All UMG (`WBP_*`, `AmmoCount`, tutorial slides) |
| `Content/Levels/` | `Ch0/` (L_0-0 … L_0-3), `Ch1/` (L_1-0 … L_1-5), `L_prototype`, `Test/` (`L_MoveTest`, `GM_NoirTest`), menu assets `GM_MM`, `P_MM`, level list `E_Levels` |
| `Content/assets/` | Taylor's 2D art: `arms/` (hand sprites and flipbooks), `clues/`, `enemies/`, `gui/`, `buildings/` |
| `Content/Mats/` | Look: `MS_ToonShader`, `M_Posterize`, `M-KuwaharaFilter`, `M-Outline`, `PostProcess-Settings`; `Burn/M_SpriteBurn`; `font/`; `glow/` |
| `Content/Niagra/` | `NS_BulletBurst`, `NS_GroundSlam` |
| `Content/Audio/` | Sounds (`Air/`, `weapon/`) |
| `AssetArtwork/` | Source art (Affinity Designer, PNG), not imported |
| `Source/GameOff24/` | C++ (new player); tests in `Private/Tests/` |
| `Tools/` | Editor scripts; `Tools/Tests/` scripted PIE tests |

## Recipes

**Add a weapon card.** Duplicate a `DA_Card_*` in `Content/BPS/Player/Cards/`, set name, flipbooks, sprite, ammo, damage and ability. Place a `BP_CardPickup` in the level and set its card. No code. Test it in `L_MoveTest` (pick up, empty it, use the ability) with screenshots.

**Add an enemy.** Child of `CBP_Enemy` in `Content/BPS/Enemies/`, art in `Content/assets/enemies/`. Place it in the level; the game mode counts enemies for the level clear (check this when you do it, and record what you find in [Features/enemies.md](Features/enemies.md)).

**Add a level.** New map in the chapter folder (`L_<chapter>-<n>`), add it to `E_Levels` / `DT_LevelName` for the level select and leaderboard, place a PlayerStart, enemies, cards, clues and a `BP_FinishLine`. Run the smoke test and the gameplay checks in [TESTING.md](TESTING.md).
