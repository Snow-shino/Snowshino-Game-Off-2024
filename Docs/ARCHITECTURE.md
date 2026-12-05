# Architecture: who owns what

One owner per mechanic. Before adding anything, find the owner here, then read its [feature pillar](Features/README.md). If this map is wrong, fix it in the same commit as the work that found out.

**Status of this map (2026-12-04):** the C++ rows come from the source code. The Blueprint rows come from asset names and the 2026-12-03 notes; their graphs were not opened when this map was written. Confirm in the editor before relying on a Blueprint row, then mark it verified here.

## Two players during the switch-over

The project has two players while levels move over (Taylor, 2026-12-03):

| | New player | Old player |
|---|---|---|
| Pawn | `BP_NoirPlayer` (child of C++ `ANoirCharacter`) in `Content/BPS/Player/` | `CBP_Player` in `Content/BPS/` |
| Weapons | Card Data Assets `Content/BPS/Player/Cards/DA_Card_*` (`UNoirCardData`) | `Content/BPS/Weapons/DA_*` (`DA_weapons`, `E_WeaponType`, `E_AbilityType`) |
| Pickups | `BP_CardPickup` (`ANoirCardPickup`) | `PBP_PickupAbility`, `PBP_PickupAbilityTUT` |
| Used by | `L_MoveTest` (game mode `GM_NoirTest`) | every real level (Ch0, Ch1, `L_prototype`) |

A level uses one player. Don't build anything that needs both. When a level switches, the casts to `CBP_Player` in game flow and HUD must move to the new player (or to an interface) first.

## Ownership map

| Mechanic | Owner | Readers / notes | Pillar |
|---|---|---|---|
| Movement: run, jump + coyote, slide, wall run / wall jump, slope-jump fix | `UNoirMovementComponent` (C++) | `ANoirCharacter` (camera tilt, FOV), events `OnSlideStarted/Ended`, `OnWallRunStarted/Ended`, `OnWallJumped` | [player-movement](Features/player-movement.md) |
| Input binding, camera, hands flipbooks | `ANoirCharacter` (C++), assets set on `BP_NoirPlayer` | Enhanced Input actions in `Content/BPS/IA/` | [player-movement](Features/player-movement.md) |
| Held cards, ammo, attack, abilities, swap, burn-away | `UNoirCardComponent` (C++) | HUD via `OnCardsChanged`, `OnAttack`, `OnAbilityUsed`, `OnBurnStarted/Finished`, `OnSlamLanded` | [weapon-cards](Features/weapon-cards.md) |
| Card definitions (static) | `UNoirCardData` assets `DA_Card_*` | Read by the card component and pickups; never hold runtime ammo | [weapon-cards](Features/weapon-cards.md) |
| Card pickups in levels | `ANoirCardPickup` / `BP_CardPickup` | Hand-placed, no respawn in normal levels | [weapon-cards](Features/weapon-cards.md) |
| Enemies: spotting, shooting, death | New: `ANoirEnemy` (C++) + `UNoirEnemyData` (`DA_Enemy_*`), bullets `ANoirEnemyProjectile`. Old: `CBP_Enemy` + `DA_Enemies`, `BP_EnemyBullet` | Damage arrives through `OnTakeAnyDamage` into `UNoirHealthComponent` | [enemies](Features/enemies.md) |
| Health and death (player and enemies) | `UNoirHealthComponent` (C++) | Player: MaxHealth 1, death → `ANoirGameMode::NotifyPlayerDied` → reload | [run-flow](Features/run-flow.md) |
| Run: start, timer, enemy count / clear, finish, fail, restart | New: `ANoirGameMode` (C++) + `ANoirFinishLine`. Old: `GM_Runner` + `BP_FinishLine` | Events `OnRunPhaseChanged`, `OnEnemyCountChanged`, `OnLevelCleared`, `OnLevelCompleted`, `OnGameMessage` | [run-flow](Features/run-flow.md) |
| Level list, next level, saved progress (levels finished, clues found) | `UNoirProgressSubsystem` (C++, game instance) + `UNoirGameSettings` (Project Settings > Game > Noir Runner) + `UNoirSaveGame` | `OnLevelCompleted(FNoirLevelResult)`: leaderboards bind here | [run-flow](Features/run-flow.md) |
| Leaderboard and best times | `UNoirLeaderboardSubsystem` (C++, PR #10, separate thread). Old: `St_Leaderboard`, `DT_LevelName` | Binds to `UNoirProgressSubsystem::OnLevelCompletedNative`; nothing else stores best times | [run-flow](Features/run-flow.md) |
| Clues | New: `ANoirClue` + `UNoirClueData` (`DA_Clue_*`); found clues saved by `UNoirProgressSubsystem`. Old: `BP_Clues` + `PDA_Clues` | Count in the run: `ANoirGameMode` | [clues](Features/clues.md) |
| HUD, start prompt, level complete, pause | New: `UNoirHUDWidget`, `UNoirStartWidget`, `UNoirLevelCompleteWidget`, `UNoirPauseWidget` (C++, default layout in code; `WBP_` children restyle), shown by `ANoirPlayerController`. Old: `Content/BPS/Widgets/` | Presentation only: read the owners above | [hud](Features/hud.md) |
| Main menu, level select | New: `UNoirMainMenuWidget` + `UNoirLevelEntryWidget`, `ANoirMenuGameMode` / `ANoirMenuPlayerController`, map `L_MainMenu`. Old: `WBP_MainMenu`, `WBP_LevelSelect`, `GM_MM` / `P_MM`, `E_Levels` | Level list from `UNoirGameSettings` | [menus](Features/menus.md) |
| Levels | `Content/Levels/Ch0`, `Ch1`, `L_prototype`, test level `Content/Levels/Test/L_MoveTest` | Level Blueprints: level-specific triggers only | [levels](Features/levels.md) |
| The noir look | Post-process and materials in `Content/Mats/`, Niagara in `Content/Niagra/` | Card burn material `Content/Mats/Burn/M_SpriteBurn` | [look](Features/look.md) |
| Sound | `Content/Audio/` | Played from owners' events | [audio](Features/audio.md) |
| Shared Blueprint helpers | `BPFL_Runner` | — | — |

## Rules

- Data Assets are definitions; runtime state lives in components and actors.
- Widgets never own the timer, ammo, cards, enemy count or clues.
- New weapons are new card Data Assets, not code in the player.
- The C++ module is single-player: movement modes are not network-predicted, and nothing needs them to be.
